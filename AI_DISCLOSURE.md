# AI Disclosure

Last updated: 2026-12-29

Live Chat Overlay is a human-directed project. Substantial portions of the
source code, tests, documentation, design notes and packaging recipes in this
repository were produced with AI coding assistance (OpenCode with DeepSeek
models) and reviewed, tested and edited by the maintainer, Muhammad Rashid K
(Rashocean).

## What AI assistance was used for

- Drafting and refactoring C++ overlay, GTK4/libadwaita Studio, native OBS
  plugin and Python broker code.
- Writing tests, documentation, changelog entries and packaging recipes.
- Iterating on the Studio redesign and shared-memory frame mirror with live
  screenshot verification.

## Human responsibilities

- Requirements, feature decisions, final code review and release decisions.
- Live testing of overlays, OBS source rendering, Studio workflows and the
  configured channels.
- Configuration, credentials/secrets handling and license decisions.

AI-generated code can contain mistakes. Treat this repository like any other
open-source project: review changes, run `./scripts/check.sh`, test on your
compositor/OBS version, and report bugs via GitHub Issues. No API keys,
passwords or streaming credentials are stored in this repository or were
provided to AI tools.
