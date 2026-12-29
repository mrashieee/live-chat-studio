project('live-chat-overlay', ['cpp', 'c'],
  version : '0.3.0',
  default_options : ['cpp_std=c++20', 'warning_level=2'])

wayland_client = dependency('wayland-client')
cairo = dependency('cairo')
pangocairo = dependency('pangocairo')
glib = dependency('glib-2.0')
evdev = dependency('libevdev')
gdk_pixbuf = dependency('gdk-pixbuf-2.0')

wayland_scanner = find_program('wayland-scanner')

protocol_xml = files('protocols/wlr-layer-shell-unstable-v1.xml')
layer_shell_header = custom_target('wlr-layer-shell-client-header',
  input : protocol_xml,
  output : 'wlr-layer-shell-unstable-v1-client-protocol.h',
  command : [wayland_scanner, 'client-header', '@INPUT@', '@OUTPUT@'])

layer_shell_code = custom_target('wlr-layer-shell-protocol-code',
  input : protocol_xml,
  output : 'wlr-layer-shell-unstable-v1-protocol.c',
  command : [wayland_scanner, 'private-code', '@INPUT@', '@OUTPUT@'])

xdg_shell_xml = files('protocols/xdg-shell.xml')
xdg_shell_header = custom_target('xdg-shell-client-header',
  input : xdg_shell_xml,
  output : 'xdg-shell-client-protocol.h',
  command : [wayland_scanner, 'client-header', '@INPUT@', '@OUTPUT@'])

xdg_shell_code = custom_target('xdg-shell-protocol-code',
  input : xdg_shell_xml,
  output : 'xdg-shell-protocol.c',
  command : [wayland_scanner, 'private-code', '@INPUT@', '@OUTPUT@'])

overlay_sources = [
  'src/overlay/main.cpp',
  'src/overlay/config.cpp',
  'src/overlay/storage.cpp',
  'src/overlay/broker.cpp',
  'src/overlay/wayland.cpp',
  'src/overlay/render.cpp',
  'src/overlay/chat.cpp',
  'src/overlay/emojis.cpp',
  'src/overlay/alerts.cpp',
  'src/overlay/stats.cpp',
  'src/overlay/media.cpp',
  'src/overlay/widgets.cpp',
  'src/overlay/obs_mirror.cpp',
]

executable('live-chat-overlay',
  overlay_sources + [layer_shell_header, layer_shell_code, xdg_shell_header, xdg_shell_code],
  include_directories : include_directories('src/overlay', '.'),
  dependencies : [wayland_client, cairo, pangocairo, glib, evdev, gdk_pixbuf],
  install : false)

gtk4 = dependency('gtk4')
libadwaita = dependency('libadwaita-1')
gsettings_desktop = dependency('gsettings-desktop-schemas')

studio_c_args = [
  '-DLIVE_CHAT_OVERLAY_VERSION="@0@"'.format(meson.project_version()),
  '-DGTK4_PREFIX="@0@"'.format(gtk4.get_variable(pkgconfig : 'prefix')),
  '-DGTK4_VERSION="@0@"'.format(gtk4.version()),
  '-DADW_PREFIX="@0@"'.format(libadwaita.get_variable(pkgconfig : 'prefix')),
  '-DGSETTINGS_PREFIX="@0@"'.format(gsettings_desktop.get_variable(pkgconfig : 'prefix')),
  '-DGSETTINGS_VERSION="@0@"'.format(gsettings_desktop.version()),
]

studio_sources = [
  'src/studio/main.cpp',
  'src/studio/config.cpp',
  'src/studio/ui_helpers.cpp',
  'src/studio/history.cpp',
  'src/studio/widgets.cpp',
  'src/studio/window.cpp',
]

executable('live-chat-studio',
  studio_sources,
  include_directories : include_directories('src/studio', '.'),
  dependencies : [gtk4, libadwaita, gsettings_desktop, glib],
  c_args : studio_c_args,
  cpp_args : studio_c_args,
  install : false)

# Native OBS Studio source plugin. It reads the shared-memory frame mirror
# written by each overlay process, so OBS scenes need no screen capture.
libobs = dependency('libobs', required : true)
libobs_include = libobs.get_variable(pkgconfig : 'includedir')
libobs_libdir = libobs.get_variable(pkgconfig : 'libdir')
libobs_dep = declare_dependency(
  include_directories : include_directories(libobs_include),
  link_args : ['-L' + libobs_libdir, '-Wl,-rpath,' + libobs_libdir, '-lobs'])
shared_library('live-chat-overlay-obs',
  'src/obs/live-chat-overlay.cpp',
  include_directories : include_directories('src/obs', '.'),
  dependencies : [libobs_dep],
  name_prefix : '',
  install : false)
