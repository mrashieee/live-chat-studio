# Packaging recipes

Native package recipes are provided for the main Linux packaging formats. They
all package the same `meson install` tree described in `docs/INSTALL.md`.

| Format | Location | How to build |
| --- | --- | --- |
| Debian / Ubuntu `.deb` | `debian/` (repo root) | On Debian/Ubuntu: `sudo apt install dpkg-dev debhelper devscripts` then `dpkg-buildpackage -b -us -uc` after installing the Build-Depends from `debian/control` |
| Fedora / openSUSE `.rpm` | `packaging/rpm/live-chat-overlay.spec` | On Fedora: `rpmbuild` with the BuildRequires from the spec; or run `packaging/rpm/build-rpm.sh` from a clean git tree |
| Arch Linux | `packaging/arch/PKGBUILD` | Copy into an AUR-style directory with the release tarball as `live-chat-overlay-0.5.0.tar.gz`, then `makepkg -si` |
| Flatpak | `packaging/flatpak/dev.rashix.LiveChatStudio.yml` | `flatpak-builder --user --install-deps-from=flathub --repo=repo build-dir packaging/flatpak/dev.rashix.LiveChatStudio.yml` |
| AppImage | `packaging/appimage/build-appimage.sh` | Run on Ubuntu 24.04 / Debian trixie with build deps + `appimagetool`; script creates `dist/AppDir` and the AppImage |
| Windows portable ZIP | `packaging/windows/` | Build with MSYS2/MinGW-w64 (or cross-build) then run `packaging/windows/assemble.sh`; see `packaging/windows/README.md` |

Notes:

- `/deb`, `/rpm`, Arch and AppImage package recipes build native system binaries.
  Build them on the target distribution (or in distribution-specific CI) so the
  binaries link against that distribution's libraries rather than a Nix store.
- `debian/control` includes `libobs-dev`; if a downstream distro lacks it, drop
  that Build-Depends and Meson will skip the OBS plugin automatically.
- Flatpak and AppImage are community-oriented convenience formats. Flatpak
  sandboxing may restrict layer-shell/portal behavior and cannot load the host
  OBS plugin; the Flatpak manifest is a starting point rather than a
  Flathub-ready submission (Flathub requires vendored Python wheels and an
  AppStream screenshot URL).
- Snap is not provided because snap confinement does not fit the app's model
  (launching local overlay processes, layer-shell/X11 surfaces, shared Unix
  sockets and OBS plugin integration).
- Linux packages include both the Wayland layer-shell and X11 overlay backends
  (X11 build dependencies: `libx11-dev`/`libxext-dev`/`libxfixes-dev`/`libxrandr-dev`/
  `libxcomposite-dev`, `libX11-devel`/`libXext-devel`/`libXfixes-devel`/`libXrandr-devel`/
  `libXcomposite-devel`, `libx11`/`libxext`/`libxfixes`/`libxrandr`/`libxcomposite`).
  `libXcomposite` is optional at build time and enables window capture for
  picture-in-picture widgets on X11. X11 transparency requires a
  compositing manager; Wayland layer-shell and HiDPI output selection are
  unchanged.
- Windows ships as a portable, self-contained ZIP/folder assembled by
  `packaging/windows/assemble.sh` (DLL closure, schemas, icons, GdkPixbuf
  loaders, embedded Python with requests/websockets, OBS plugin DLL and docs).
  It needs no installer or admin rights; see `packaging/windows/README.md`.
- Release source: https://github.com/mrashieee/live-chat-studio
- Before uploading packages to a distro archive, adjust maintainer details and
  source tarball URLs for that archive's conventions.
- `.github/workflows/packages.yml` builds `.deb`, `.rpm` and Arch packages on
  native container images when triggered manually or by a `v*` tag push; the
  artifacts are uploaded to the workflow run.
