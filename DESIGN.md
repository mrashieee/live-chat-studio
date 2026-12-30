# Live Chat Studio design contract

## Brief

- **Reader:** a streamer or open-source contributor on a Linux desktop (Wayland or X11),
  often mid-stream, checking whether overlays are live and adjusting style fast.
- **Environment:** desktop window 900–1300 px wide, keyboard and mouse, system
  light/dark Adwaita theme.
- **One action:** see service/channel state and turn overlays on or off without
  hunting through settings.
- **Content inventory:** 3 channels, 3 overlay processes + shared broker,
  chat/alerts/stats styles, per-platform stat rows, N widgets, comment/alert
  history (1000/100), config backup, local files.
- **Constraint:** GTK4 + libadwaita 1.10, project-local dependencies only, no
  network calls from Studio, config files stay backwards compatible.

## Metaphor

A compact broadcast control room: a live status sheet first, then focused desks
for surfaces, channels, styling, and data. Not a marketing page, not a card grid.

## Tokens (libadwaita native)

Use libadwaita named colors and classes instead of hardcoded hex values:

- surfaces/ink: `@window_bg_color`, `@window_fg_color`, `@card_bg_color`,
  `@accent_color`, `@accent_bg_color`, `@accent_fg_color`
- type: GTK system font; classes `title-1`, `heading`, `body`, `caption`,
  `dim-label`, `numeric` for counters
- spacing: 4 px grid; page header margins 28 px top / 28 px side; group spacing
  provided by `AdwPreferencesPage`
- radius: Adwaita defaults; pills use 999 px
- accent: one accent (system accent color); used for primary action, active
  status pills and selected sidebar row only

## Layout rules

- Global header: master overlay switch (unlabeled, tooltip), Edit all, window
  title + live subtitle, Apply changes, overflow menu.
- Sidebar (`.navigation-sidebar`, 224 px): Live / Configure / Data sections.
- Content: page heading + one-line description fixed above a scrolling
  `AdwPreferencesPage` (libadwaita clamp width keeps forms readable).
- No bottom status bar; the header shows live process count and Apply state.
- One primary action visible at all times: Apply changes.

## Component inventory

- `page_wrap`: heading + description + preferences page.
- `status_pill`: on/off state text pill (`pill-on` / `pill-off`).
- Overview: service + broker status, channel rows with linked pills, quick
  actions, live recent-chat card, overlay shortcut hints.
- Surfaces: process rows with state pill + switch, placement/edit controls,
  hide/show/reset, broker reload.
- Channels: per-platform entry groups with dynamic linked descriptions, output
  selector.
- Chat / Alerts / Stats: grouped preference rows; alert queue controls first;
  per-event alert images and sounds in expander rows.
- Widgets: per-widget expander cards (title + live value) with clean field
  labels, controls inside; empty state when none exist.
- Data: history, export/import, open folders/files, About in overflow menu.

## Rejected directions

- Purple/blue gradients, glass cards, dashboard KPI tiles: generic AI slop and
  no bearing on a streamer's control task.
- Tabs across the top for 8 pages: cramped labels and no grouping of live vs
  configuration areas; sidebar scales better.
- Web/OBS-style browser UI: this is a native Linux tool, libadwaita patterns
  keep it installable without a web runtime.

## Checklist

- [x] One obvious live/off state in header and Overview.
- [x] Every state shown with text, not color alone.
- [x] Body copy uses system contrast; muted text uses `dim-label`.
- [x] Buttons and switches are native GTK controls with keyboard focus.
- [x] No hardcoded colors outside libadwaita tokens and custom pill CSS.
- [x] No new dependencies or network access in Studio.
- [x] Live screenshot verification in dark theme; light theme inherits Adwaita.

---

<p align="center">
  <sub><strong>Live Chat Studio</strong> · Built by <a href="https://github.com/mrashieee">Muhammad Rashid K</a> · MIT licensed · © 2026</sub>
</p>
