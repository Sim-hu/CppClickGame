{
  description = "CppClickGame - raylib クリッカーゲーム";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs = { self, nixpkgs, flake-utils }:
    flake-utils.lib.eachDefaultSystem (system:
      let
        pkgs = nixpkgs.legacyPackages.${system};

        # ランタイムライブラリパス (NixOS で OpenGL/X11/Wayland を使うために必須)
        runtimeLibs = with pkgs; lib.makeLibraryPath [
          libGL
          mesa
          libx11
          libxcursor
          libxinerama
          libxrandr
          libxi
          libxext
          libxfixes
          wayland
          libxkbcommon
          glfw
        ];
      in
      {
        packages.default = pkgs.stdenv.mkDerivation {
          pname = "CppClickGame";
          version = "1.0.0";
          src = ./.;

          nativeBuildInputs = with pkgs; [
            cmake
            pkg-config
            makeWrapper
          ];

          buildInputs = with pkgs; [
            raylib
            glfw
            libGL
            mesa
          ];

          # nix build 用: LD_LIBRARY_PATH をバイナリにラップ
          postFixup = ''
            wrapProgram $out/bin/CppClickGame \
              --prefix LD_LIBRARY_PATH : "${runtimeLibs}"
          '';
        };

        devShells.default = pkgs.mkShell {
          buildInputs = with pkgs; [
            cmake
            gcc
            pkg-config
            raylib
            glfw
            libGL
            mesa
            libx11
            libxcursor
            libxinerama
            libxrandr
            libxi
            libxext
            libxfixes
            wayland
            libxkbcommon
            gdb
            clang-tools
          ];

          shellHook = ''
            export LD_LIBRARY_PATH="${runtimeLibs}:$LD_LIBRARY_PATH"
            echo "CppClickGame 開発環境 ready!"
            echo "ビルド: mkdir -p build && cd build && cmake .. && make"
          '';
        };
      }
    );
}
