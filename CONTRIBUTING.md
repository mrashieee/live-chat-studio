# Contributing

Live Chat Overlay is a single-maintainer project by
[Muhammad Rashid K](https://github.com/mrashieee). Small, focused contributions
are welcome. The project favours small, focused changes and readable module
boundaries.

## Development setup

```bash
git clone https://github.com/mrashieee/live-chat-studio.git
cd live-chat-studio
nix develop --accept-flake-config
meson setup build
meson compile -C build
```

Run the checks (compiles, Python syntax check and offline backend tests):

```bash
./scripts/check.sh
```

Distro package dependencies and generic Meson install steps are documented in
[docs/INSTALL.md](docs/INSTALL.md).

## Project conventions

- **C++ overlay**: put new behaviour in the module that owns that responsibility
  (see `docs/ARCHITECTURE.md`). Shared globals live in
  `src/overlay/overlay.hpp`. Avoid growing `main.cpp`.
- **Studio**: Gtk widget state lives in `src/studio/studio.hpp`; keep config
  reading/writing in `config.cpp`, generic rows in `ui_helpers.cpp`, widget
  cards in `widgets.cpp`, and the shell/pages in `window.cpp`. Follow the
  design contract in `DESIGN.md`: libadwaita tokens, one accent, native
  controls, status text paired with color. `docs/screenshots/` holds the
  README screenshots.
- **Backend**: one module per platform under `backend/live_chat_backend/`.
  Network/platform parsing must not leak into the C++ processes.
- **OBS plugin**: frame mirror layout lives in `src/obs/obs_shm.h`; overlay
  processes publish frames from `src/overlay/obs_mirror.cpp` and `render.cpp`;
  the OBS source implementation is `src/obs/live-chat-overlay.cpp`. Keep the
  mirror path and seqlock layout compatible between both sides.
- **No new global dependencies**: add build/runtime tools to `flake.nix` and
  document runtime command requirements.
- Keep config files backwards compatible: missing keys should fall back to
  defaults and removed keys should be cleaned by Studio's
  `clean_legacy_config_keys()`.
- Overlay state belongs in XDG paths. Do not hardcode user home paths in code.
- Do not commit secrets, tokens, local config files, build directories or
  downloaded media/emote caches.

## Adding a platform or event

1. Add/finish the worker in `backend/live_chat_backend/<platform>.py`.
2. Emit records through `sink.emit(platform, kind, author, text, badge)`.
3. Add alert filtering in `src/overlay/alerts.cpp` and, if needed, a Studio
   switch/config key in `src/studio/`.
4. Document new keys in `docs/CONFIGURATION.md`.

## Testing checklist

Before opening a pull request:

- `./scripts/check.sh` succeeds (meson compile, Python syntax and backend tests).
- Start each overlay mode you touched and confirm it connects/renders without
  errors in stderr.
- For Studio changes, open Studio, exercise the affected rows, and confirm Apply
  updates a running overlay live.
- For OBS plugin changes, run `./scripts/install-obs-plugin.sh`, restart OBS,
  and verify the Live Chat Overlay source renders while the overlay service is
  running (including while overlays are hidden from the desktop).
- For widget changes, add/remove the widget and check that
  `widget-<id>.conf` and `widget-<id>-geometry.conf` are cleaned up.

## Pull requests

- Keep changes scoped and explain user-visible behaviour.
- Include manual verification notes (commands/screenshots) in the description.
- Update docs when adding config keys, commands, widget types or keybinds.

## License

By contributing, you agree that your contributions are licensed under the MIT
License.

---

<p align="center">
  <sub><strong>Live Chat Studio</strong> · Built by <a href="https://github.com/mrashieee">Muhammad Rashid K</a> · MIT licensed · © 2026</sub>
</p>
