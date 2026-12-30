(function () {
  'use strict';

  var params = new URLSearchParams(window.location.search);
  var V = params.has('vertical');
  document.body.dataset.format = V ? 'vertical' : 'horizontal';
  var W = V ? 1080 : 1920;
  var H = V ? 1920 : 1080;
  var DURATION = 30;

  var stage = document.getElementById('stage');

  function $(sel, root) { return (root || document).querySelector(sel); }
  function $all(sel, root) { return Array.prototype.slice.call((root || document).querySelectorAll(sel)); }
  function clamp(x, a, b) { return Math.max(a === undefined ? 0 : a, Math.min(b === undefined ? 1 : b, x)); }
  function prog(t, a, b) { return clamp((t - a) / (b - a)); }
  function lerp(a, b, p) { return a + (b - a) * p; }
  function easeOutCubic(p) { p = 1 - p; return 1 - p * p * p; }
  function easeInCubic(p) { return p * p * p; }
  function easeInOutCubic(p) { return p < 0.5 ? 4 * p * p * p : 1 - Math.pow(-2 * p + 2, 3) / 2; }
  function easeOutExpo(p) { return p >= 1 ? 1 : 1 - Math.pow(2, -10 * p); }
  function easeOutBack(p, s) { s = s === undefined ? 1.35 : s; return 1 + (s + 1) * Math.pow(p - 1, 3) + s * Math.pow(p - 1, 2); }
  function bump(t, center, halfWidth) {
    var p = clamp(1 - Math.abs(t - center) / halfWidth);
    return p * p * (3 - 2 * p);
  }
  function sampleKeys(t, keys, ease) {
    ease = ease || easeInOutCubic;
    if (t <= keys[0][0]) return keys[0][1];
    var last = keys[keys.length - 1];
    if (t >= last[0]) return last[1];
    for (var i = 0; i < keys.length - 1; i++) {
      var a = keys[i], b = keys[i + 1];
      if (t >= a[0] && t <= b[0]) {
        var p = ease((t - a[0]) / (b[0] - a[0]));
        if (typeof a[1] === 'number') return lerp(a[1], b[1], p);
        var out = {};
        for (var k in a[1]) out[k] = lerp(a[1][k], b[1][k], p);
        return out;
      }
    }
    return last[1];
  }
  function bezier2(p0, p1, p2, p) {
    var q = 1 - p;
    return q * q * p0 + 2 * q * p * p1 + p * p * p2;
  }
  function pad2(n) { return n < 10 ? '0' + n : '' + n; }

  // Measured from docs/screenshots cropped to 1120x1018.
  var BOXES = {
    'control-room': {
      apply: { x: 828, y: 5, w: 132, h: 35, num: '01' },
      channels: { x: 385, y: 344, w: 573, h: 163, num: '02' },
      recent: { x: 385, y: 831, w: 573, h: 113, num: '03' }
    },
    'surfaces': {
      processes: { x: 385, y: 210, w: 573, h: 163, num: '01' },
      placement: { x: 385, y: 438, w: 573, h: 138, num: '02' },
      broker: { x: 385, y: 676, w: 573, h: 68, num: '03' }
    },
    'widgets': {
      add: { x: 384, y: 210, w: 574, h: 53, num: '01' },
      opacity: { x: 384, y: 619, w: 574, h: 53, num: '02' },
      controls: { x: 384, y: 784, w: 574, h: 53, num: '03' }
    }
  };

  var BEATS = [
    {
      id: 'control', shot: 'control-room', head: '#head-control', rows: '#rows-control',
      showHead: [2.96, 3.40], hide: [7.42, 7.82],
      boxes: [
        { key: 'apply', show: 3.55, pulses: [4.15] },
        { key: 'channels', show: 4.55, pulses: [] },
        { key: 'recent', show: 5.55, pulses: [] }
      ]
    },
    {
      id: 'surfaces', shot: 'surfaces', head: '#head-surfaces', rows: '#rows-surfaces',
      showHead: [8.04, 8.48], hide: [12.42, 12.82],
      boxes: [
        { key: 'processes', show: 8.64, pulses: [] },
        { key: 'placement', show: 9.74, pulses: [] },
        { key: 'broker', show: 10.84, pulses: [] }
      ]
    },
    {
      id: 'widgets', shot: 'widgets', head: '#head-widgets', rows: '#rows-widgets',
      showHead: [13.04, 13.48], hide: [17.30, 17.68],
      boxes: [
        { key: 'add', show: 13.64, pulses: [] },
        { key: 'opacity', show: 14.74, pulses: [] },
        { key: 'controls', show: 15.74, pulses: [16.20] }
      ]
    }
  ];

  var edgeEls = {};
  var pinEls = {};
  var rowEls = {};
  var headEls = {};
  var shotEls = {
    'control-room': document.getElementById('shot-control-room'),
    'surfaces': document.getElementById('shot-surfaces'),
    'widgets': document.getElementById('shot-widgets')
  };

  // Build edge boxes + pins once.
  BEATS.forEach(function (beat) {
    edgeEls[beat.id] = {};
    pinEls[beat.id] = {};
    beat.boxes.forEach(function (b) {
      var def = BOXES[beat.shot][b.key];
      var el = document.createElement('div');
      el.className = 'edge-box anim';
      el.style.left = def.x + 'px';
      el.style.top = def.y + 'px';
      el.style.width = def.w + 'px';
      el.style.height = def.h + 'px';
      el.innerHTML = '<span class="corner tl"></span><span class="corner tr"></span><span class="corner br"></span><span class="corner bl"></span>';
      document.getElementById('edge-layer').appendChild(el);
      edgeEls[beat.id][b.key] = el;

      var pin = document.createElement('div');
      pin.className = 'pin anim';
      pin.textContent = def.num;
      pin.style.left = (def.x + def.w + 12) + 'px';
      pin.style.top = (def.y + def.h / 2 - 19) + 'px';
      document.getElementById('pin-layer').appendChild(pin);
      pinEls[beat.id][b.key] = pin;
    });
  });

  // Collect DOM refs.
  BEATS.forEach(function (beat) {
    headEls[beat.id] = {
      root: $(beat.head),
      lines: $all('.beat-title .line-inner', $(beat.head)),
      rule: $('.rule', $(beat.head)),
      eyebrow: $('.eyebrow', $(beat.head))
    };
    rowEls[beat.id] = $all('.row', $(beat.rows));
  });

  var consoleEl = document.getElementById('console');
  var cursorEl = document.getElementById('cursor');
  var rippleEl = document.getElementById('ripple');
  var scanEl = document.getElementById('scanline');

  var hookBrand = document.getElementById('hook-brand');
  var hookTitle = $('.hook-title');
  var hookL1 = document.getElementById('hook-l1');
  var hookL2 = document.getElementById('hook-l2');
  var hookMeta = document.getElementById('hook-meta');
  var hookChips = $all('.chip', hookMeta);

  var obsCopy = document.getElementById('obs-copy');
  var obsEyebrow = $('.eyebrow', obsCopy);
  var obsLines = $all('.obs-title .line-inner', obsCopy);
  var obsSub = $('.obs-sub', obsCopy);
  var obsChips = $('.obs-chips', obsCopy);
  var obsVisual = document.getElementById('obs-visual');
  var obsChat = document.getElementById('obs-chat');
  var chatLines = $all('.chat-line', obsChat);
  var obsWidget = document.getElementById('obs-widget');
  var obsCounter = document.getElementById('obs-counter');
  var obsBar = document.getElementById('obs-bar');
  var obsAlert = document.getElementById('obs-alert');
  var obsFlow = document.getElementById('obs-flow');
  var flowChips = $all('.flow-chip', obsFlow);
  var flowPulse = document.getElementById('flow-pulse');
  var obsFeatures = $all('.feature-row', document.getElementById('obs-features'));

  var montageCopy = document.getElementById('montage-copy');
  var montageLines = $all('.montage-title .line-inner', montageCopy);
  var montageRule = $('.rule', montageCopy);
  var montageSub = $('.montage-sub', montageCopy);
  var montageChips = document.getElementById('montage-chips');
  var montageChipEls = $all('.chip', montageChips);
  var recapCards = {};
  $all('.recap-card').forEach(function (el) { recapCards[el.dataset.card] = el; });

  var endIcon = document.getElementById('end-icon');
  var endHalo = $('.end-halo');
  var endBrand = document.getElementById('end-brand');
  var endL1 = document.getElementById('end-l1');
  var endL2 = document.getElementById('end-l2');
  var endTitle = $('.end-title');
  var endUrl = document.getElementById('end-url');
  var urlShine = document.getElementById('url-shine');
  var endChips = document.getElementById('end-chips');
  var endChipEls = $all('.chip', endChips);
  var endVersion = document.getElementById('end-version');
  var fadeEl = document.getElementById('fade');

  var glowA = document.getElementById('glow-a');
  var glowB = document.getElementById('glow-b');
  var bgGrid = document.getElementById('bg-grid');
  var sweepEl = document.getElementById('sweep');

  // Deterministic particles.
  var particles = [];
  var particleRoot = document.getElementById('particles');
  (function () {
    var seed = 20261230;
    function rnd() { seed = (seed * 1664525 + 1013904223) % 4294967296; return seed / 4294967296; }
    for (var i = 0; i < 24; i++) {
      var el = document.createElement('span');
      el.className = 'particle';
      particleRoot.appendChild(el);
      particles.push({
        el: el,
        x: rnd() * W,
        y: rnd() * H,
        r: 1.2 + rnd() * 2.4,
        vx: (rnd() - 0.5) * 10,
        vy: -4 - rnd() * 14,
        phase: rnd() * 6.283,
        alpha: 0.10 + rnd() * 0.24
      });
    }
  })();

  // Console camera path.
  var consoleKeysH = [
    [0.00, { x: 1150, y: 203, s: 0.665 }],
    [0.78, { x: 1128, y: 197, s: 0.672 }],
    [2.30, { x: 1128, y: 197, s: 0.672 }],
    [3.05, { x: 150, y: 190, s: 0.80357 }],
    [7.20, { x: 150, y: 185, s: 0.812 }],
    [8.10, { x: 870, y: 190, s: 0.80357 }],
    [12.20, { x: 870, y: 185, s: 0.812 }],
    [13.10, { x: 150, y: 190, s: 0.80357 }],
    [17.40, { x: 150, y: 185, s: 0.812 }],
    [17.78, { x: 150, y: 185, s: 0.812 }],
    [18.18, { x: 210, y: 398, s: 0.64 }]
  ];
  var consoleKeysV = [
    [0.00, { x: 104, y: 808, s: 0.74 }],
    [0.78, { x: 103, y: 742, s: 0.78 }],
    [2.30, { x: 103, y: 742, s: 0.78 }],
    [3.05, { x: 80, y: 400, s: 0.82143 }],
    [7.20, { x: 80, y: 395, s: 0.83 }],
    [8.10, { x: 80, y: 406, s: 0.82143 }],
    [12.20, { x: 80, y: 399, s: 0.831 }],
    [13.10, { x: 80, y: 400, s: 0.82143 }],
    [17.40, { x: 80, y: 395, s: 0.83 }],
    [17.78, { x: 80, y: 395, s: 0.83 }],
    [18.18, { x: 80, y: 640, s: 0.70 }]
  ];

  var glowKeysH = [
    [0.00, { x: 900, y: -20 }],
    [2.60, { x: 900, y: -20 }],
    [3.15, { x: -40, y: 38 }],
    [7.40, { x: -40, y: 38 }],
    [8.15, { x: 680, y: 38 }],
    [12.40, { x: 680, y: 38 }],
    [13.15, { x: -40, y: 38 }],
    [17.40, { x: -40, y: 38 }],
    [18.15, { x: 690, y: -40 }],
    [22.50, { x: 690, y: -40 }],
    [23.15, { x: 710, y: -20 }],
    [26.10, { x: 710, y: -20 }],
    [26.75, { x: 320, y: -30 }],
    [30.00, { x: 320, y: -30 }]
  ];
  var glowKeysV = [
    [0.00, { x: 40, y: 560 }],
    [2.60, { x: 40, y: 560 }],
    [3.15, { x: 40, y: 220 }],
    [12.40, { x: 40, y: 220 }],
    [13.15, { x: 40, y: 220 }],
    [17.40, { x: 40, y: 220 }],
    [18.15, { x: 40, y: 150 }],
    [22.50, { x: 40, y: 150 }],
    [23.15, { x: 40, y: 330 }],
    [26.10, { x: 40, y: 330 }],
    [26.75, { x: 40, y: 280 }],
    [30.00, { x: 40, y: 280 }]
  ];

  var sweepTimes = [2.55, 7.95, 12.95, 17.95, 22.95, 26.42];

  // Montage card configs.
  var recapCfgH = [
    { key: 'control', x: 850, y: 560, w: 460, rot: -4.5, z: 2, phase: 0.4, enter: 23.02, fromX: -66, fromY: 62, fromRot: 4.0 },
    { key: 'surfaces', x: 1068, y: 196, w: 500, rot: 1.4, z: 3, phase: 2.1, enter: 23.14, fromX: 34, fromY: 82, fromRot: -2.4 },
    { key: 'widgets', x: 1310, y: 584, w: 460, rot: 5.2, z: 1, phase: 4.0, enter: 23.26, fromX: 70, fromY: 62, fromRot: -4.8 }
  ];
  var recapCfgV = [
    { key: 'control', x: 82, y: 796, w: 520, rot: -7.0, z: 1, phase: 0.3, enter: 23.02, fromX: -70, fromY: 90, fromRot: 4.0 },
    { key: 'surfaces', x: 228, y: 632, w: 640, rot: 1.2, z: 3, phase: 2.2, enter: 23.14, fromX: 40, fromY: 100, fromRot: -2.6 },
    { key: 'widgets', x: 488, y: 842, w: 500, rot: 6.6, z: 2, phase: 4.1, enter: 23.26, fromX: 84, fromY: 84, fromRot: -4.6 }
  ];

  recapCfgH.forEach(function (c) {
    var el = recapCards[c.key];
    el.style.width = c.w + 'px';
    el.style.height = (c.w * 1018 / 1120) + 'px';
    el.style.zIndex = c.z;
  });
  recapCfgV.forEach(function (c) {
    var el = recapCards[c.key];
    el.style.width = c.w + 'px';
    el.style.height = (c.w * 1018 / 1120) + 'px';
    el.style.zIndex = c.z;
  });

  function updateHook(t) {
    var exitP = easeInCubic(prog(t, 2.08, 2.55));
    var exitA = 1 - exitP;

    var brandP = easeOutCubic(prog(t, 0.06, 0.54));
    hookBrand.style.opacity = brandP * exitA;
    hookBrand.style.transform = 'translateY(' + (16 * (1 - brandP) - 28 * exitP) + 'px)';
    var icon = $('.app-icon', hookBrand);
    if (icon) icon.style.transform = 'scale(' + lerp(0.82, 1, easeOutBack(prog(t, 0.06, 0.62), 1.25)) + ')';

    hookTitle.style.opacity = exitA;
    hookTitle.style.transform = 'translateY(' + (-38 * exitP) + 'px)';

    var p1 = easeOutExpo(prog(t, 0.14, 0.78));
    var p2 = easeOutExpo(prog(t, 0.28, 0.96));
    hookL1.style.transform = 'translateY(' + (118 * (1 - p1)) + '%)';
    hookL2.style.transform = 'translateY(' + (118 * (1 - p2)) + '%)';

    hookMeta.style.opacity = exitA;
    hookMeta.style.transform = 'translateY(' + (-22 * exitP) + 'px)';
    hookChips.forEach(function (chip, i) {
      var p = easeOutCubic(prog(t, 1.26 + i * 0.10, 1.62 + i * 0.10));
      chip.style.opacity = p;
      chip.style.transform = 'translateY(' + (14 * (1 - p)) + 'px)';
    });
  }

  function updateConsole(t) {
    var keys = V ? consoleKeysV : consoleKeysH;
    var state = sampleKeys(t, keys, easeInOutCubic);
    var alpha = 1;
    if (t < 0.24) alpha = 0;
    else if (t < 0.78) alpha = easeOutCubic(prog(t, 0.24, 0.78));
    if (t > 17.80) alpha *= 1 - easeInCubic(prog(t, 17.80, 18.16));
    var driftX = Math.sin(t * 0.55) * 1.6;
    var driftY = Math.cos(t * 0.48) * 1.8;
    consoleEl.style.transform = 'translate(' + (state.x + driftX) + 'px,' + (state.y + driftY) + 'px) scale(' + state.s + ')';
    consoleEl.style.opacity = alpha;

    // Crossfade screenshots.
    var outControl = easeInOutCubic(prog(t, 7.82, 8.22));
    var inSurfaces = easeInOutCubic(prog(t, 7.82, 8.22));
    var outSurfaces = easeInOutCubic(prog(t, 12.82, 13.22));
    var inWidgets = easeInOutCubic(prog(t, 12.82, 13.22));
    shotEls['control-room'].style.opacity = (1 - outControl);
    shotEls['surfaces'].style.opacity = inSurfaces * (1 - outSurfaces);
    shotEls['widgets'].style.opacity = inWidgets;

    // Hook scanline.
    if (t >= 0.82 && t <= 2.06) {
      var sp = prog(t, 0.82, 2.06);
      var e = Math.sin(Math.PI * sp);
      scanEl.style.opacity = e * 0.85;
      scanEl.style.transform = 'translateY(' + lerp(-100, 1040, easeInOutCubic(sp)) + 'px)';
    } else {
      scanEl.style.opacity = 0;
    }
  }

  function updateBeats(t) {
    BEATS.forEach(function (beat) {
      var head = headEls[beat.id];
      var hIn = easeOutCubic(prog(t, beat.showHead[0], beat.showHead[1]));
      var hOut = easeInCubic(prog(t, beat.hide[0], beat.hide[1]));
      var hA = hIn * (1 - hOut);
      head.root.style.opacity = hA;
      head.root.style.transform = 'translateY(' + (24 * (1 - hIn) - 18 * hOut) + 'px)';
      head.lines.forEach(function (line, i) {
        var lp = easeOutExpo(prog(t, beat.showHead[0] + i * 0.09, beat.showHead[0] + i * 0.09 + 0.56));
        line.style.transform = 'translateY(' + (116 * (1 - lp)) + '%)';
      });
      var rp = easeOutCubic(prog(t, beat.showHead[0] + 0.22, beat.showHead[0] + 0.52));
      head.rule.style.transform = 'scaleX(' + rp + ')';

      var rows = rowEls[beat.id];
      beat.boxes.forEach(function (b, idx) {
        var inP = prog(t, b.show, b.show + 0.32);
        var inE = easeOutCubic(inP);
        var outE = easeInCubic(prog(t, beat.hide[0], beat.hide[1]));
        var vis = inE * (1 - outE);
        var pulse = 0;
        (b.pulses || []).forEach(function (pt) { pulse = Math.max(pulse, bump(t, pt, 0.30)); });
        var edge = edgeEls[beat.id][b.key];
        var pin = pinEls[beat.id][b.key];
        var scale = 1.15 - 0.15 * inE + 0.018 * pulse;
        edge.style.opacity = vis;
        edge.style.transform = 'scale(' + scale + ')';
        edge.style.filter = 'brightness(' + (1 + 0.45 * pulse) + ')';
        var pinE = easeOutBack(prog(t, b.show + 0.10, b.show + 0.48), 1.2);
        pin.style.opacity = vis * clamp(prog(t, b.show + 0.06, b.show + 0.34));
        pin.style.transform = 'scale(' + ((0.62 + 0.38 * pinE) * (1 + 0.06 * pulse)) + ')';

        var row = rows[idx];
        if (row) {
          var rowIn = easeOutCubic(prog(t, b.show, b.show + 0.30));
          row.style.opacity = rowIn * (1 - outE);
          row.style.transform = 'translateY(' + (20 * (1 - rowIn) - 10 * outE) + 'px)';
        }
      });
    });
  }

  function updateCursor(t) {
    var active = false, cx = 0, cy = 0, opacity = 0, press = 1;
    var clickTime = -10, tx = 0, ty = 0, rippleOn = false;

    if (t >= 3.34 && t <= 5.02) {
      active = true;
      var moveP = easeInOutCubic(prog(t, 3.42, 4.04));
      cx = bezier2(1020, 960, 894, moveP);
      cy = bezier2(690, 260, 24, moveP);
      opacity = easeOutCubic(prog(t, 3.34, 3.54)) * (1 - easeInCubic(prog(t, 4.74, 5.02)));
      clickTime = 4.15; tx = 894; ty = 24;
      press = 1 - 0.12 * bump(t, 4.15, 0.07);
    } else if (t >= 15.54 && t <= 17.06) {
      active = true;
      var moveW = easeInOutCubic(prog(t, 15.62, 16.12));
      cx = bezier2(980, 790, 625, moveW);
      cy = bezier2(880, 900, 810, moveW);
      opacity = easeOutCubic(prog(t, 15.54, 15.74)) * (1 - easeInCubic(prog(t, 16.78, 17.06)));
      clickTime = 16.20; tx = 625; ty = 810;
      press = 1 - 0.12 * bump(t, 16.20, 0.07);
    }

    if (active) {
      cursorEl.style.opacity = opacity;
      cursorEl.style.transform = 'translate(' + (cx - 4) + 'px,' + (cy - 3) + 'px) scale(' + press + ')';
    } else {
      cursorEl.style.opacity = 0;
    }

    var rStart = clickTime;
    var rEnd = clickTime + 0.64;
    if (t >= rStart && t <= rEnd) {
      rippleOn = true;
      var rp = prog(t, rStart, rEnd);
      rippleEl.style.left = tx + 'px';
      rippleEl.style.top = ty + 'px';
      rippleEl.style.opacity = Math.pow(1 - rp, 1.4) * 0.95;
      rippleEl.style.transform = 'scale(' + (0.30 + easeOutCubic(rp) * 1.35) + ')';
    } else {
      rippleEl.style.opacity = 0;
    }
  }

  function updateObs(t) {
    var enter = easeOutCubic(prog(t, 18.10, 18.56));
    var exit = easeInCubic(prog(t, 22.52, 22.96));
    var visible = enter * (1 - exit);

    obsCopy.style.opacity = 1 - exit;
    obsCopy.style.transform = 'translateX(' + (-26 * exit) + 'px)';

    var eb = easeOutCubic(prog(t, 18.14, 18.46));
    obsEyebrow.style.opacity = eb;
    obsEyebrow.style.transform = 'translateY(' + (10 * (1 - eb)) + 'px)';

    obsLines.forEach(function (line, i) {
      var lp = easeOutExpo(prog(t, 18.20 + i * 0.11, 18.76 + i * 0.11));
      line.style.transform = 'translateY(' + (118 * (1 - lp)) + '%)';
    });

    var subP = easeOutCubic(prog(t, 18.94, 19.36));
    obsSub.style.opacity = subP;
    obsSub.style.transform = 'translateY(' + (12 * (1 - subP)) + 'px)';

    var chP = easeOutCubic(prog(t, 19.34, 19.72));
    obsChips.style.opacity = chP;
    obsChips.style.transform = 'translateY(' + (10 * (1 - chP)) + 'px)';

    var visIn = easeOutCubic(prog(t, 18.10, 18.78));
    var visOut = easeInCubic(prog(t, 22.44, 22.88));
    var push = 1 + 0.022 * easeInOutCubic(prog(t, 18.55, 22.40));
    var scale = lerp(0.955, 1, visIn) * push * lerp(1, 0.968, visOut);
    var ty = 58 * (1 - visIn) - 34 * visOut;
    obsVisual.style.opacity = visIn * (1 - visOut);
    obsVisual.style.transform = 'translateY(' + ty + 'px) scale(' + scale + ')';

    // Chat block.
    var chatIn = easeOutCubic(prog(t, 19.04, 19.42));
    obsChat.style.opacity = chatIn;
    obsChat.style.transform = 'translateX(' + (-22 * (1 - chatIn)) + 'px)';
    chatLines.forEach(function (line, i) {
      var lp = easeOutCubic(prog(t, 19.32 + i * 0.26, 19.60 + i * 0.26));
      line.style.opacity = lp;
      line.style.transform = 'translateX(' + (-14 * (1 - lp)) + 'px)';
    });

    // Counter widget: 7 -> 8 on the tick.
    var wIn = easeOutCubic(prog(t, 19.42, 19.82));
    var tickP = bump(t, 20.96, 0.26);
    obsWidget.style.opacity = wIn;
    obsWidget.style.transform = 'translateX(' + (26 * (1 - wIn)) + 'px) scale(' + (1 + 0.040 * tickP) + ')';
    obsCounter.textContent = t >= 20.92 ? '8' : '7';
    obsCounter.style.transform = 'scale(' + (1 + 0.16 * tickP) + ')';
    obsCounter.style.color = tickP > 0.05 ? '#9BD4FF' : '#F6FAFF';
    obsBar.style.width = (36 + 6 * easeOutCubic(prog(t, 20.92, 21.30))) + '%';

    // Alert pops one at a time.
    var alertIn = easeOutBack(prog(t, 20.24, 20.62), 1.15);
    var alertOut = easeInCubic(prog(t, 21.28, 21.54));
    var alertA = clamp(prog(t, 20.24, 20.50)) * (1 - alertOut);
    obsAlert.style.opacity = alertA;
    obsAlert.style.transform = 'translateY(' + (-12 * (1 - alertIn)) + 'px) scale(' + (0.88 + 0.12 * alertIn - 0.04 * alertOut) + ')';

    // Source flow strip.
    var flowIn = easeOutCubic(prog(t, 21.36, 21.74));
    obsFlow.style.opacity = flowIn;
    obsFlow.style.transform = 'translateY(' + (12 * (1 - flowIn)) + 'px)';
    flowChips.forEach(function (chip, i) {
      var p = easeOutCubic(prog(t, 21.36 + i * 0.12, 21.70 + i * 0.12));
      chip.style.opacity = p;
      chip.style.transform = 'translateY(' + (8 * (1 - p)) + 'px)';
    });
    if (t >= 21.87 && t <= 22.50) {
      var fp = prog(t, 21.87, 22.50);
      flowPulse.style.opacity = Math.sin(Math.PI * fp) * 0.95;
      flowPulse.style.left = (easeInOutCubic(fp) * 106) + 'px';
    } else {
      flowPulse.style.opacity = 0;
    }

    // Vertical-only feature rows.
    obsFeatures.forEach(function (row, i) {
      var p = easeOutCubic(prog(t, 19.32 + i * 0.46, 19.64 + i * 0.46));
      var out = easeInCubic(prog(t, 22.44, 22.86));
      row.style.opacity = p * (1 - out);
      row.style.transform = 'translateY(' + (18 * (1 - p) - 10 * out) + 'px)';
    });

    if (V) {
      obsFeatures.forEach(function (row, i) {
        row.style.display = visible > 0 || (t > 19 && t < 23) ? 'flex' : 'flex';
      });
    }
  }

  function updateMontage(t) {
    var inP = easeOutCubic(prog(t, 23.02, 23.44));
    var outP = easeInCubic(prog(t, 26.06, 26.46));
    var alive = inP * (1 - outP);

    montageCopy.style.opacity = alive;
    montageCopy.style.transform = 'translateY(' + (24 * (1 - inP) - 18 * outP) + 'px)';

    montageLines.forEach(function (line, i) {
      var lp = easeOutExpo(prog(t, 23.08 + i * 0.10, 23.64 + i * 0.10));
      line.style.transform = 'translateY(' + (116 * (1 - lp)) + '%)';
    });
    var ruleP = easeOutCubic(prog(t, 23.34, 23.66));
    montageRule.style.transform = 'scaleX(' + ruleP + ')';

    var subP = easeOutCubic(prog(t, 23.56, 23.92));
    montageSub.style.opacity = subP;
    montageSub.style.transform = 'translateY(' + (10 * (1 - subP)) + 'px)';

    montageChips.style.opacity = alive;
    montageChips.style.transform = 'translateY(' + (16 * (1 - easeOutCubic(prog(t, 23.78, 24.18))) - 14 * outP) + 'px)';
    montageChipEls.forEach(function (chip, i) {
      var p = easeOutCubic(prog(t, 23.80 + i * 0.08, 24.12 + i * 0.08));
      chip.style.opacity = p;
      chip.style.transform = 'translateY(' + (10 * (1 - p)) + 'px)';
    });

    var cfgs = V ? recapCfgV : recapCfgH;
    cfgs.forEach(function (c) {
      var el = recapCards[c.key];
      var ep = easeOutExpo(prog(t, c.enter, c.enter + 0.74));
      var xp = easeInCubic(prog(t, 26.02, 26.42));
      var floatX = Math.sin(t * 0.70 + c.phase) * 4;
      var floatY = Math.cos(t * 0.58 + c.phase * 1.7) * 6;
      var floatR = Math.sin(t * 0.52 + c.phase * 0.8) * 0.55;
      var x = c.x + c.fromX * (1 - ep) + floatX + 40 * xp;
      var y = c.y + c.fromY * (1 - ep) + floatY - 28 * xp;
      var rot = c.rot + c.fromRot * (1 - ep) + floatR - 2.5 * xp;
      var sc = lerp(0.92, 1, ep) * (1 + 0.035 * xp);
      el.style.opacity = clamp(prog(t, c.enter, c.enter + 0.28)) * (1 - xp);
      el.style.transform = 'translate(' + x + 'px,' + y + 'px) rotate(' + rot + 'deg) scale(' + sc + ')';
    });
  }

  function updateEnd(t) {
    var iconP = easeOutBack(prog(t, 26.46, 27.02), 1.35);
    var iconIn = clamp(prog(t, 26.46, 26.86));
    endIcon.style.opacity = iconIn;
    endIcon.style.transform = 'translateY(' + (18 * (1 - iconIn)) + 'px) scale(' + (0.58 + 0.42 * iconP + 0.012 * Math.sin((t - 27) * 1.8) * clamp(prog(t, 27.0, 28))) + ')';

    var haloA = easeOutCubic(prog(t, 26.45, 27.1));
    endHalo.style.opacity = haloA * (0.82 + 0.08 * Math.sin((t - 27) * 1.4));
    endHalo.style.transform = 'scale(' + (0.86 + 0.14 * haloA + 0.018 * Math.sin((t - 27) * 1.2)) + ')';

    var brandP = easeOutCubic(prog(t, 26.82, 27.20));
    endBrand.style.opacity = brandP;
    endBrand.style.transform = 'translateY(' + (12 * (1 - brandP)) + 'px)';

    var l1 = easeOutExpo(prog(t, 26.90, 27.50));
    var l2 = easeOutExpo(prog(t, 27.04, 27.66));
    endL1.style.transform = 'translateY(' + (116 * (1 - l1)) + '%)';
    endL2.style.transform = 'translateY(' + (116 * (1 - l2)) + '%)';

    var urlP = easeOutCubic(prog(t, 27.32, 27.78));
    endUrl.style.opacity = urlP;
    endUrl.style.transform = 'translateY(' + (22 * (1 - urlP)) + 'px) scale(' + (0.96 + 0.04 * urlP) + ')';

    if (t >= 28.08 && t <= 28.82) {
      var sp = easeInOutCubic(prog(t, 28.08, 28.82));
      urlShine.style.opacity = 1;
      urlShine.style.transform = 'translateX(' + (sp * 1050) + 'px) skewX(-18deg)';
    } else {
      urlShine.style.opacity = 0;
    }

    endChips.style.opacity = clamp(prog(t, 27.72, 27.92));
    endChips.style.transform = 'translateY(' + (12 * (1 - easeOutCubic(prog(t, 27.72, 28.12)))) + 'px)';
    endChipEls.forEach(function (chip, i) {
      var p = easeOutCubic(prog(t, 27.74 + i * 0.08, 28.06 + i * 0.08));
      chip.style.opacity = p;
      chip.style.transform = 'translateY(' + (8 * (1 - p)) + 'px)';
    });

    var verP = easeOutCubic(prog(t, 28.15, 28.52));
    endVersion.style.opacity = verP;
    endVersion.style.transform = 'translateY(' + (10 * (1 - verP)) + 'px)';
  }

  function updateBackground(t) {
    var g = sampleKeys(t, V ? glowKeysV : glowKeysH, easeInOutCubic);
    var pulse = 0.88 + 0.06 * Math.sin(t * 1.15);
    glowA.style.transform = 'translate(' + (g.x + Math.sin(t * 0.35) * 18) + 'px,' + (g.y + Math.cos(t * 0.31) * 14) + 'px)';
    glowA.style.opacity = pulse;
    var bx = (V ? 80 : 640) + Math.sin(t * 0.24 + 1.4) * 150;
    var by = (V ? 600 : 140) + Math.cos(t * 0.21 + 0.6) * 120;
    glowB.style.transform = 'translate(' + bx + 'px,' + by + 'px)';
    glowB.style.opacity = 0.72;

    bgGrid.style.transform = 'translate(' + (Math.sin(t * 0.11) * 16 - t * 2.2) + 'px,' + (Math.cos(t * 0.09) * 12 - t * 1.4) + 'px)';

    particles.forEach(function (p) {
      var x = (p.x + p.vx * t) % (W + 120);
      if (x < -60) x += W + 120;
      var y = (p.y + p.vy * t - 60) % (H + 120);
      if (y < -60) y += H + 120;
      y += Math.sin(t * 0.45 + p.phase) * 12;
      var tw = 0.75 + 0.25 * Math.sin(t * 1.2 + p.phase);
      p.el.style.width = p.r + 'px';
      p.el.style.height = p.r + 'px';
      p.el.style.transform = 'translate(' + x + 'px,' + y + 'px)';
      p.el.style.opacity = p.alpha * tw;
    });

    var sweepA = 0, sweepX = 0;
    for (var i = 0; i < sweepTimes.length; i++) {
      var s0 = sweepTimes[i], sd = 0.92;
      if (t >= s0 && t <= s0 + sd) {
        var sp = easeInOutCubic(prog(t, s0, s0 + sd));
        sweepA = Math.sin(Math.PI * sp) * 0.72;
        sweepX = lerp(-100, W + 700, sp);
        break;
      }
    }
    sweepEl.style.opacity = sweepA;
    sweepEl.style.transform = 'translateX(' + sweepX + 'px) rotate(18deg)';

    fadeEl.style.opacity = 1 - easeOutCubic(prog(t, 0.0, 0.26));
  }

  function seek(t) {
    t = Math.max(0, Math.min(DURATION, t));
    updateBackground(t);
    updateHook(t);
    updateConsole(t);
    updateBeats(t);
    updateCursor(t);
    updateObs(t);
    updateMontage(t);
    updateEnd(t);
  }

  function waitForImages() {
    var imgs = $all('img');
    return Promise.all(imgs.map(function (img) {
      if (img.complete && img.naturalWidth > 0) return Promise.resolve();
      return new Promise(function (resolve) {
        img.addEventListener('load', resolve, { once: true });
        img.addEventListener('error', resolve, { once: true });
      });
    })).then(function () {
      return Promise.all(imgs.map(function (img) {
        if (img.decode) return img.decode().catch(function () {});
        return Promise.resolve();
      }));
    });
  }

  window.seek = seek;

  waitForImages().then(function () {
    seek(0);
    document.body.classList.add('ready');
    window.__ready = true;
    window.__duration = DURATION;
    if (!params.has('render')) {
      var start = null;
      function loop(now) {
        if (start === null) start = now;
        var t = ((now - start) / 1000) % DURATION;
        seek(t);
        window.requestAnimationFrame(loop);
      }
      window.requestAnimationFrame(loop);
    }
  });
})();