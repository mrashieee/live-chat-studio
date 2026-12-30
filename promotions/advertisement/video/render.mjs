#!/usr/bin/env node
/**
 * Deterministic frame renderer for the Live Chat Studio promo.
 * Uses Chromium headless + raw CDP (no npm dependencies, no GUI windows).
 *
 * Usage:
 *   node render.mjs --format horizontal --stills 0.5,4.5,9.2 --outdir /tmp/opencode/stills
 *   node render.mjs --format horizontal --fps 30 --duration 30 --outdir /tmp/opencode/frames-h
 */
import { spawn } from 'node:child_process';
import { mkdirSync, writeFileSync, existsSync, rmSync, readFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const __dirname = dirname(fileURLToPath(import.meta.url));
const args = process.argv.slice(2);
function arg(name, fallback = null) {
  const i = args.indexOf('--' + name);
  return i >= 0 && i + 1 < args.length ? args[i + 1] : fallback;
}
function flag(name) { return args.includes('--' + name); }

const format = arg('format', 'horizontal');
const vertical = format === 'vertical';
const width = vertical ? 1080 : 1920;
const height = vertical ? 1920 : 1080;
const fps = Number(arg('fps', '30'));
const duration = Number(arg('duration', '30'));
const outdir = resolve(arg('outdir', '/tmp/opencode/video-render'));
const stillsArg = arg('stills', null);
const stills = stillsArg ? stillsArg.split(',').map((s) => Number(s.trim())) : null;
const quality = arg('quality', 'png'); // png or jpeg

mkdirSync(outdir, { recursive: true });

const profileDir = '/tmp/opencode/chrome-video-profile-' + process.pid;
rmSync(profileDir, { recursive: true, force: true });
mkdirSync(profileDir, { recursive: true });

const chromium = spawn('chromium', [
  '--headless=new',
  '--no-sandbox',
  '--disable-gpu',
  '--hide-scrollbars',
  '--no-first-run',
  '--no-default-browser-check',
  '--disable-background-networking',
  '--disable-extensions',
  '--disable-sync',
  '--disable-background-timer-throttling',
  '--disable-renderer-backgrounding',
  '--disable-features=Translate,BackForwardCache',
  '--force-device-scale-factor=1',
  '--remote-debugging-port=0',
  '--user-data-dir=' + profileDir,
  'about:blank',
], { stdio: ['ignore', 'ignore', 'pipe'] });

let chromiumStderr = '';
chromium.stderr.on('data', (d) => { chromiumStderr += d.toString(); });

function sleep(ms) { return new Promise((r) => setTimeout(r, ms)); }

async function waitForDevTools() {
  const portFile = join(profileDir, 'DevToolsActivePort');
  for (let i = 0; i < 200; i++) {
    if (existsSync(portFile)) {
      const txt = readFileSync(portFile, 'utf8').trim().split('\n');
      if (txt.length >= 1) return Number(txt[0]);
    }
    await sleep(50);
  }
  throw new Error('Chromium DevToolsActivePort not found. ' + chromiumStderr.slice(0, 800));
}

class CDP {
  constructor(wsUrl) {
    this.nextId = 1;
    this.pending = new Map();
    this.listeners = [];
    this.ws = new WebSocket(wsUrl);
    this.ws.addEventListener('message', (ev) => {
      const msg = JSON.parse(ev.data);
      if (msg.id) {
        const p = this.pending.get(msg.id);
        if (p) {
          this.pending.delete(msg.id);
          if (msg.error) p.reject(new Error(msg.error.message || JSON.stringify(msg.error)));
          else p.resolve(msg.result);
        }
      } else {
        for (const fn of this.listeners) fn(msg);
      }
    });
    this.ready = new Promise((res, rej) => {
      this.ws.addEventListener('open', res, { once: true });
      this.ws.addEventListener('error', rej, { once: true });
    });
  }
  async send(method, params = {}) {
    await this.ready;
    const id = this.nextId++;
    return new Promise((resolve, reject) => {
      this.pending.set(id, { resolve, reject });
      this.ws.send(JSON.stringify({ id, method, params }));
    });
  }
  on(fn) { this.listeners.push(fn); }
  close() { try { this.ws.close(); } catch {} }
}

function evaluate(cdp, expression, awaitPromise = false) {
  return cdp.send('Runtime.evaluate', {
    expression,
    returnByValue: true,
    awaitPromise,
  });
}

async function main() {
  const port = await waitForDevTools();
  let targets;
  for (let i = 0; i < 100; i++) {
    try {
      targets = await (await fetch('http://127.0.0.1:' + port + '/json/list')).json();
      if (targets.some((t) => t.type === 'page')) break;
    } catch {}
    await sleep(50);
  }
  const page = targets.find((t) => t.type === 'page');
  if (!page) throw new Error('No page target');
  const cdp = new CDP(page.webSocketDebuggerUrl);
  await cdp.send('Page.enable');
  await cdp.send('Runtime.enable');
  await cdp.send('Emulation.setDeviceMetricsOverride', {
    width, height, deviceScaleFactor: 1, mobile: false,
  });
  await cdp.send('Emulation.setDefaultBackgroundColorOverride', {
    color: { r: 5, g: 7, b: 11, a: 1 },
  });

  const url = pathToFileURL(join(__dirname, 'index.html')).href + '?render=1' + (vertical ? '&vertical=1' : '');
  const loadPromise = new Promise((resolve) => {
    const handler = (msg) => {
      if (msg.method === 'Page.loadEventFired') resolve();
    };
    cdp.on(handler);
  });
  await cdp.send('Page.navigate', { url });
  await loadPromise;

  for (let i = 0; i < 200; i++) {
    const r = await evaluate(cdp, 'window.__ready === true');
    if (r.result && r.result.value === true) break;
    await sleep(50);
  }
  await evaluate(cdp, 'document.fonts && document.fonts.ready ? document.fonts.ready.then(() => true) : true', true);
  await evaluate(cdp, 'window.__ready === true');

  async function capture(t, file) {
    await evaluate(cdp, 'window.seek(' + t + ')');
    const shot = await cdp.send('Page.captureScreenshot', {
      format: quality === 'jpeg' ? 'jpeg' : 'png',
      ...(quality === 'jpeg' ? { quality: 98 } : {}),
      fromSurface: true,
      captureBeyondViewport: false,
    });
    writeFileSync(file, Buffer.from(shot.data, 'base64'));
  }

  const ext = quality === 'jpeg' ? 'jpg' : 'png';
  const t0 = Date.now();
  if (stills) {
    for (const t of stills) {
      const file = join(outdir, 'still-' + format + '-' + t.toFixed(2).replace('.', '_') + '.' + ext);
      await capture(t, file);
      console.log('still ' + t.toFixed(2) + 's -> ' + file);
    }
  } else {
    const total = Math.round(fps * duration);
    for (let f = 0; f < total; f++) {
      const t = f / fps;
      const file = join(outdir, 'frame_' + String(f).padStart(5, '0') + '.' + ext);
      await capture(t, file);
      if (f % 60 === 0 || f === total - 1) {
        const elapsed = ((Date.now() - t0) / 1000).toFixed(1);
        console.log('frame ' + f + '/' + total + ' (' + elapsed + 's)');
      }
    }
  }
  console.log('done in ' + ((Date.now() - t0) / 1000).toFixed(1) + 's');
  cdp.close();
  chromium.kill('SIGKILL');
  rmSync(profileDir, { recursive: true, force: true });
}

main().catch((err) => {
  console.error(err);
  try { chromium.kill('SIGKILL'); } catch {}
  try { rmSync(profileDir, { recursive: true, force: true }); } catch {}
  process.exit(1);
});
