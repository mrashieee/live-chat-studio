# Copyright (c) 2026 Muhammad Rashid K
{
  description = "Wayland live chat, alerts, stats and widget overlays for YouTube Live, Twitch and Kick";

  inputs.nixpkgs.url = "https://releases.nixos.org/nixos/unstable/nixos-27.05pre1151249.cdaea047fcab/nixexprs.tar.zst";

  outputs = { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
      python = pkgs.python3.withPackages (ps: with ps; [ websockets requests ]);

      package = pkgs.stdenv.mkDerivation {
        pname = "live-chat-overlay";
        version = "0.6.0";

        src = pkgs.lib.cleanSourceWith {
          src = ./.;
          filter = path: type:
            let base = baseNameOf path; in
            !(builtins.elem base [
              "build"
              ".git"
              ".ruff_cache"
              "result"
              "__pycache__"
            ]);
        };

        nativeBuildInputs = with pkgs; [
          meson
          ninja
          pkg-config
          wayland-scanner
          makeWrapper
        ];

        buildInputs = with pkgs; [
          wayland
          wayland-protocols
          wlr-protocols
          cairo
          pango
          glib
          libevdev
          libx11
          libxext
          libxfixes
          libxrender
          libxrandr
          libxcomposite
          python
          gtk4
          libadwaita
          gdk-pixbuf
          gsettings-desktop-schemas
          obs-studio
        ];

        postFixup = ''
          for f in live-chat-broker chat-backend; do
            wrapProgram "$out/bin/$f" --prefix PATH : ${python}/bin
          done
        '';

        meta = with pkgs.lib; {
          description = "Wayland/X11 live chat, alerts, statistics and widgets with an OBS source plugin";
          license = licenses.mit;
          platforms = platforms.linux;
          mainProgram = "live-chat-studio";
        };
      };
    in {
      packages.${system} = {
        default = package;
        live-chat-overlay = package;
      };

      apps.${system} = {
        default = {
          type = "app";
          program = "${package}/bin/live-chat-studio";
        };
        live-chat-studio = {
          type = "app";
          program = "${package}/bin/live-chat-studio";
        };
      };

      checks.${system}.default = package;

      devShells.${system}.default = pkgs.mkShell {
        name = "live-chat-overlay";

        nativeBuildInputs = with pkgs; [
          pkg-config
          meson
          ninja
          wayland-scanner
        ];

        buildInputs = with pkgs; [
          wayland
          wayland-protocols
          wlr-protocols
          cairo
          pango
          glib
          libevdev
          libx11
          libxext
          libxfixes
          libxrender
          libxrandr
          libxcomposite
          python
          gtk4
          libadwaita
          gdk-pixbuf
          obs-studio
        ];

        packages = with pkgs; [
          gcc
          gdb
        ];

        shellHook = ''
          echo "live-chat-overlay dev environment" >&2
          echo "  build: meson setup build && meson compile -C build" >&2
          echo "  studio: ./bin/live-chat-studio" >&2
          echo "  check:  ./scripts/check.sh" >&2
        '';
      };
    };
}
