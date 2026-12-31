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
2. Run live-chat-studio.exe. Nothing runs yet: the first-run setup dialog opens
   with every service and overlay off.
3. Pick the services you use (YouTube, Twitch, Kick), optionally paste a link,
   and switch on the overlays you want (Chat, Alerts, Statistics, Widgets).
   Press Start selected overlays, or Save without starting.
4. You can change this later: Channels has per-service switches and links
   (press Apply changes); Surfaces and Overview > Setup assistant select and
   toggle overlays. The header switch starts only the overlays you selected.

Overlays are click-through by default. Use Edit all or Edit on Surfaces to
move/resize them, adjust opacity or hide them. Hidden overlays keep feeding the
OBS source plugin and reappear with Show all.

Widgets also include a Picture-in-picture widget: capture a window (for example
window:Discord) or region (region:x,y,w,h), or play a video with
video:C:\path\to\video.mp4 (needs ffmpeg.exe and ffprobe.exe on PATH). Set media
opacity and loop, use the edit-mode play/pause, -10s/+10s skip and timeline,
reload or mark it private. Every widget can choose its layer and be hidden from
the OBS source mirror; Windows also excludes private widgets from screen capture.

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
- Logs from Studio, overlays, widgets and the broker are written to
  %USERPROFILE%\.local\state\live-chat-overlay\live-chat-studio.log.
  Open History & files -> Application log file in Studio to copy or open it.
- External optional tools: curl.exe (media URL downloads), tar.exe (config
  export/import). Both ship with current Windows 10/11.

Built by Muhammad Rashid K (https://github.com/mrashieee)
Live Chat Studio · MIT licensed · © 2026
https://github.com/mrashieee/live-chat-studio
