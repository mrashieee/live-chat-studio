Live Chat Studio for Windows
===========================

Requirements
------------
- Windows 10 or Windows 11 (64-bit)
- Optional: OBS Studio for capturing an overlay surface without screen capture
- Everything else is bundled: GTK4, libadwaita, Cairo/Pango, GdkPixbuf,
  the Python broker runtime and its requests/websockets dependencies.

Quick start
-----------
1. Extract this folder somewhere permanent, for example
   C:\Users\<you>\Apps\LiveChatStudio\
2. Run live-chat-studio.exe.
3. Open Channels, paste your YouTube / Twitch / Kick channel link and press
   Apply changes.
4. Turn on the switch in the header (or individual switches on Surfaces).

Overlays are click-through by default. Use Edit all or Edit on Surfaces to
move/resize them, adjust opacity or hide them. Hidden overlays keep feeding the
OBS source plugin and reappear with Show all.

Windows controls
----------------
- The overlays are native layered windows (WS_EX_LAYERED, always on top,
  click-through). No screen capture is required for the OBS source plugin.
- LIVE_CHAT_OVERLAY_WIN_SCALE=1..4 overrides the per-monitor DPI scale.
- output_name selects a monitor device name such as \\.\DISPLAY1
  (Surfaces > Output selector).
- Config, state and cache live under %USERPROFILE%\.config,
  %USERPROFILE%\.local\state and %USERPROFILE%\.cache in the
  live-chat-overlay folder (the same layout Studio shows on History & files).

OBS plugin
----------
If obs-plugins\64bit\live-chat-overlay.dll is present in this package, copy
obs-plugins\64bit\live-chat-overlay.dll into
  <OBS install>\obs-plugins\64bit\
and copy data\obs-plugins\live-chat-overlay into
  <OBS install>\data\obs-plugins\live-chat-overlay\
Then start OBS and add a "Live Chat Overlay" source. One source renders one
surface (chat, alerts, stats, widget or media); hidden overlays keep updating
the OBS source.

Troubleshooting
---------------
- If the overlay window is blank, check Windows display scaling and try
  setting LIVE_CHAT_OVERLAY_WIN_SCALE=1.
- If alert sounds or spoken alerts do nothing, check the file paths in Alerts
  and make sure Windows PowerShell is available (used for MediaPlayer and
  System.Speech).
- The broker log is written to %USERPROFILE%\.local\state\live-chat-overlay\broker.log.
- External optional tools: curl.exe (media URL downloads), tar.exe (config
  export/import). Both ship with current Windows 10/11.

Built by Muhammad Rashid K (https://github.com/mrashieee)
Live Chat Studio · MIT licensed · © 2026
https://github.com/mrashieee/live-chat-studio
