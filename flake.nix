{
  description = "Live chat, alerts, stats and widget overlays for YouTube Live, Twitch and Kick (C++ Wayland layer-shell)";

  inputs.nixpkgs.url = "https://releases.nixos.org/nixos/unstable/nixos-27.05pre1151249.cdaea047fcab/nixexprs.tar.zst";

  outputs = { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
      python = pkgs.python3.withPackages (ps: with ps; [ websockets requests ]);
    in {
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
