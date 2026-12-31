Name:           live-chat-overlay
Version:        0.6.0
Release:        1%{?dist}
Summary:        Wayland and X11 live chat, alerts, statistics and widget overlays

License:        MIT AND GPL-2.0-or-later
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  meson
BuildRequires:  ninja-build
BuildRequires:  gcc-c++
BuildRequires:  pkgconfig
BuildRequires:  wayland-devel
BuildRequires:  wayland-protocols-devel
BuildRequires:  libX11-devel
BuildRequires:  libXext-devel
BuildRequires:  libXfixes-devel
BuildRequires:  libXrender-devel
BuildRequires:  libXrandr-devel
BuildRequires:  libXcomposite-devel
BuildRequires:  cairo-devel
BuildRequires:  pango-devel
BuildRequires:  glib2-devel
BuildRequires:  libevdev-devel
BuildRequires:  gdk-pixbuf2-devel
BuildRequires:  gtk4-devel
BuildRequires:  libadwaita-devel
BuildRequires:  gsettings-desktop-schemas-devel
%if 0%{?fedora} || 0%{?suse_version}
BuildRequires:  obs-studio-devel
%endif

Requires:       python3-requests
Requires:       python3-websockets
Recommends:     curl
Suggests:       niri
Suggests:       obs-studio

%description
A native Linux overlay suite for streaming: combined YouTube Live, Twitch and
Kick chat, one-at-a-time animated alerts, per-platform statistics with goals,
and a placeable widget builder. Uses Wayland layer-shell on compatible
compositors or a native X11 ARGB window on X11 desktops. Includes Live Chat
Studio, a GTK4/libadwaita control room, and an optional native OBS source
plugin for camera-only scenes without screen capture.

%prep
%autosetup -n %{name}-%{version}

%build
%meson -Dobs_plugin_dir=%{_libdir}/obs-plugins
%meson_build

%install
%meson_install

%files
%{_bindir}/chat-backend
%{_bindir}/live-chat-overlay
%{_bindir}/live-chat-alerts
%{_bindir}/live-chat-stats
%{_bindir}/live-chat-media
%{_bindir}/live-chat-widget
%{_bindir}/live-chat-widget-slot
%{_bindir}/live-chat-studio
%{_bindir}/live-chat-broker
%{_libexecdir}/live-chat-overlay/*
%{_datadir}/live-chat-overlay/backend
%{_datadir}/applications/dev.rashix.LiveChatStudio.desktop
%{_datadir}/metainfo/dev.rashix.LiveChatStudio.metainfo.xml
%{_datadir}/icons/hicolor/scalable/apps/dev.rashix.LiveChatStudio.svg
%{_datadir}/icons/hicolor/256x256/apps/dev.rashix.LiveChatStudio.png
%{_datadir}/doc/live-chat-overlay
%if 0%{?fedora} || 0%{?suse_version}
%{_libdir}/obs-plugins/live-chat-overlay-obs.so
%{_datadir}/obs/obs-plugins/live-chat-overlay/en-US.ini
%{_datadir}/obs/obs-plugins/live-chat-overlay/icon.png
%endif

%changelog
* Thu Dec 31 2026 Muhammad Rashid K (Rashocean) <mrashieee@users.noreply.github.com> - 0.6.0-1
- Embedded video widget replacing PiP, in-app updates, live views, widget counters, OBS icon and UI fixes.
* Thu Dec 31 2026 Muhammad Rashid K (Rashocean) <mrashieee@users.noreply.github.com> - 0.5.0-1
- Customizable widget corner radius and unified versioned application log file.
- Picture-in-picture media controls, per-widget display/layer/privacy controls and first-run setup.
* Tue Dec 29 2026 Muhammad Rashid K (Rashocean) <mrashieee@users.noreply.github.com> - 0.4.0-1
- Initial RPM package.
