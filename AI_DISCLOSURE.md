# AI Disclosure

Last updated: 2026-12-30

Live Chat Overlay is a human-directed project. Substantial portions of the
source code, tests, documentation, design notes and packaging recipes in this
repository were produced with AI coding assistance (OpenCode with DeepSeek
models) and reviewed, tested and edited by the maintainer, Muhammad Rashid K
(Rashocean).

## What AI assistance was used for

- Drafting and refactoring C++ overlay, GTK4/libadwaita Studio, native OBS
  plugin and Python broker code, including the X11 and Windows platform ports.
- Writing tests, documentation, changelog entries and packaging recipes
  (including the portable Windows package assembler).
- Iterating on the Studio redesign, shared-memory frame mirror and Windows
  build with headless screenshot/Wine verification.

## Human responsibilities

- Requirements, feature decisions, final code review and release decisions.
- Live testing of overlays, OBS source rendering, Studio workflows and the
  configured channels; Windows support was exercised under Wine/Xvfb during
  development and still benefits from hardware QA on Windows 10/11 + OBS.
- Configuration, credentials/secrets handling and license decisions.

AI-generated code can contain mistakes. Treat this repository like any other
open-source project: review changes, run `./scripts/check.sh`, test on your
compositor/OBS version, and report bugs via GitHub Issues. No API keys,
passwords or streaming credentials are stored in this repository or were
provided to AI tools.

---

<p align="center">
  <sub><strong>Live Chat Studio</strong> · Built by <a href="https://github.com/mrashieee">Muhammad Rashid K</a> · MIT licensed · © 2026</sub>
</p>
