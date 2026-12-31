# Copyright (c) 2026 Muhammad Rashid K
project('live-chat-overlay', ['cpp', 'c'],
  version : '0.6.0',
  default_options : ['cpp_std=c++20', 'warning_level=2'])

cairo = dependency('cairo')
pangocairo = dependency('pangocairo')
glib = dependency('glib-2.0')
gdk_pixbuf = dependency('gdk-pixbuf-2.0')

is_windows = host_machine.system() == 'windows'

overlay_sources = [
  'src/overlay/main.cpp',
  'src/overlay/config.cpp',
  'src/overlay/storage.cpp',
  'src/overlay/broker.cpp',
  'src/overlay/render.cpp',
  'src/overlay/chat.cpp',
  'src/overlay/emojis.cpp',
  'src/overlay/alerts.cpp',
  'src/overlay/stats.cpp',
  'src/overlay/media.cpp',
  'src/overlay/widgets.cpp',
  'src/overlay/pip.cpp',
  'src/overlay/obs_mirror.cpp',
]

if is_windows
  overlay_sources += ['src/overlay/win32.cpp']
  overlay_deps = [cairo, pangocairo, glib, gdk_pixbuf]
  overlay_cpp_args = ['-DWIN32_LEAN_AND_MEAN', '-DNOMINMAX']
  overlay_deps += declare_dependency(link_args : ['-lws2_32', '-lgdi32', '-luser32'])
  overlay_extra_sources = []
else
  wayland_client = dependency('wayland-client')
  evdev = dependency('libevdev')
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

  screencopy_xml = files('protocols/wlr-screencopy-unstable-v1.xml')
  screencopy_header = custom_target('wlr-screencopy-client-header',
    input : screencopy_xml,
    output : 'wlr-screencopy-unstable-v1-client-protocol.h',
    command : [wayland_scanner, 'client-header', '@INPUT@', '@OUTPUT@'])

  screencopy_code = custom_target('wlr-screencopy-protocol-code',
    input : screencopy_xml,
    output : 'wlr-screencopy-unstable-v1-protocol.c',
    command : [wayland_scanner, 'private-code', '@INPUT@', '@OUTPUT@'])

  relative_pointer_xml = files('protocols/relative-pointer-unstable-v1.xml')
  relative_pointer_header = custom_target('relative-pointer-client-header',
    input : relative_pointer_xml,
    output : 'relative-pointer-unstable-v1-client-protocol.h',
    command : [wayland_scanner, 'client-header', '@INPUT@', '@OUTPUT@'])

  relative_pointer_code = custom_target('relative-pointer-protocol-code',
    input : relative_pointer_xml,
    output : 'relative-pointer-unstable-v1-protocol.c',
    command : [wayland_scanner, 'private-code', '@INPUT@', '@OUTPUT@'])

  overlay_sources += ['src/overlay/wayland.cpp', 'src/overlay/x11.cpp']

  x11 = dependency('x11', required : false)
  xfixes = dependency('xfixes', required : false)
  xext = dependency('xext', required : false)
  xrender = dependency('xrender', required : false)
  xrandr = dependency('xrandr', required : false)
  xcomposite = dependency('xcomposite', required : false)
  overlay_deps = [wayland_client, cairo, pangocairo, glib, evdev, gdk_pixbuf]
  overlay_cpp_args = []
  if x11.found() and xfixes.found() and xext.found() and xrender.found()
    overlay_deps += [x11, xfixes, xext, xrender]
    overlay_cpp_args += ['-DHAVE_X11']
    if xrandr.found()
      overlay_deps += xrandr
      overlay_cpp_args += ['-DHAVE_XRANDR']
    endif
    if xcomposite.found()
      overlay_deps += xcomposite
      overlay_cpp_args += ['-DHAVE_XCOMPOSITE']
    endif
  endif
  overlay_extra_sources = [layer_shell_header, layer_shell_code, xdg_shell_header, xdg_shell_code,
                           screencopy_header, screencopy_code,
                           relative_pointer_header, relative_pointer_code]
endif

overlay_cpp_args += ['-DLIVE_CHAT_OVERLAY_VERSION="@0@"'.format(meson.project_version())]

executable('live-chat-overlay-bin',
  overlay_sources + overlay_extra_sources,
  include_directories : include_directories('src/overlay', '.'),
  dependencies : overlay_deps,
  cpp_args : overlay_cpp_args,
  install : true,
  install_dir : join_paths(get_option('libexecdir'), 'live-chat-overlay'))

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
  'src/studio/updater.cpp',
  'src/studio/window.cpp',
]
if is_windows
  studio_sources += import('windows').compile_resources(
    'data/windows/studio.rc',
    include_directories : include_directories('.'))
endif

executable('live-chat-studio-bin',
  studio_sources,
  include_directories : include_directories('src/studio', '.'),
  dependencies : [gtk4, libadwaita, gsettings_desktop, glib],
  c_args : studio_c_args,
  cpp_args : studio_c_args,
  win_subsystem : is_windows ? 'windows' : 'console',
  install : true,
  install_dir : join_paths(get_option('libexecdir'), 'live-chat-overlay'))

# Native OBS Studio source plugin (optional when libobs headers are present).
libobs = dependency('libobs', required : false)
if libobs.found()
  libobs_include = libobs.get_variable(pkgconfig : 'includedir')
  libobs_libdir = libobs.get_variable(pkgconfig : 'libdir')
  libobs_dep = declare_dependency(
    include_directories : include_directories(libobs_include),
    link_args : ['-L' + libobs_libdir, '-lobs'])
  obs_has_theme_icons = meson.get_compiler('cpp').compiles('''
#include <obs/obs-module.h>
int test_obs_theme_icons() {
  obs_source_info info = {};
  info.get_dark_icon = nullptr;
  info.get_light_icon = nullptr;
  return 0;
}
''', args : ['-I' + libobs_include], name : 'OBS source theme icon callbacks')
  obs_install_dir = get_option('obs_plugin_dir')
  if obs_install_dir == ''
    obs_install_dir = join_paths(get_option('libdir'), 'obs-plugins')
  endif
  shared_library('live-chat-overlay-obs',
    'src/obs/live-chat-overlay.cpp',
    include_directories : include_directories('src/obs', '.'),
    dependencies : [libobs_dep],
    cpp_args : obs_has_theme_icons ? ['-DHAVE_OBS_SOURCE_ICONS'] : [],
    name_prefix : '',
    install : true,
    install_dir : obs_install_dir)
  install_data('src/obs/data/locale/en-US.ini',
    'src/obs/data/icon.png',
    install_dir : join_paths(get_option('datadir'), 'obs', 'obs-plugins', 'live-chat-overlay'))
else
  message('libobs not found: skipping native OBS plugin (install OBS development headers to build it)')
endif

# Installed launchers and desktop integration.
prefix = get_option('prefix')
libexecdir_abs = get_option('libexecdir')
if not libexecdir_abs.startswith('/')
  libexecdir_abs = join_paths(prefix, libexecdir_abs)
endif
datadir_abs = get_option('datadir')
if not datadir_abs.startswith('/')
  datadir_abs = join_paths(prefix, datadir_abs)
endif
libexecdir_rel = libexecdir_abs
if libexecdir_abs.startswith(prefix + '/')
  libexecdir_rel = libexecdir_abs.replace(prefix + '/', '')
endif
datadir_rel = datadir_abs
if datadir_abs.startswith(prefix + '/')
  datadir_rel = datadir_abs.replace(prefix + '/', '')
endif
wrapper_conf = configuration_data()
wrapper_conf.set('LIBEXECDIR_REL', libexecdir_rel)
wrapper_conf.set('DATADIR_REL', datadir_rel)
foreach wrapper_name : ['live-chat-overlay', 'live-chat-alerts', 'live-chat-stats',
                        'live-chat-media', 'live-chat-widget', 'live-chat-studio',
                        'live-chat-broker', 'chat-backend']
  configure_file(
    input : 'packaging/live-chat-wrapper.sh.in',
    output : wrapper_name,
    configuration : wrapper_conf,
    install_dir : get_option('bindir'),
    install_mode : 'rwxr-xr-x')
endforeach
install_data('bin/live-chat-widget-slot',
  install_dir : get_option('bindir'),
  install_mode : 'rwxr-xr-x')

install_subdir('backend/live_chat_backend',
  install_dir : join_paths(get_option('datadir'), 'live-chat-overlay', 'backend'),
  exclude_directories : ['__pycache__'])
install_data('backend/chat_backend.py',
  install_dir : join_paths(get_option('datadir'), 'live-chat-overlay', 'backend'))

install_data('data/dev.rashix.LiveChatStudio.desktop',
  install_dir : join_paths(get_option('datadir'), 'applications'))
install_data('data/dev.rashix.LiveChatStudio.metainfo.xml',
  install_dir : join_paths(get_option('datadir'), 'metainfo'))
install_data('data/icons/dev.rashix.LiveChatStudio.svg',
  install_dir : join_paths(get_option('datadir'), 'icons', 'hicolor', 'scalable', 'apps'))
install_data('data/icons/dev.rashix.LiveChatStudio.png',
  install_dir : join_paths(get_option('datadir'), 'icons', 'hicolor', '256x256', 'apps'))

install_data(['README.md', 'CHANGELOG.md', 'CONTRIBUTING.md', 'DESIGN.md', 'LICENSE', 'NOTICE.md', 'AI_DISCLOSURE.md'],
  install_dir : join_paths(get_option('datadir'), 'doc', 'live-chat-overlay'))
install_subdir('docs',
  install_dir : join_paths(get_option('datadir'), 'doc', 'live-chat-overlay'))
install_data('LICENSES/GPL-2.0.txt',
  install_dir : join_paths(get_option('datadir'), 'doc', 'live-chat-overlay', 'licenses'))
