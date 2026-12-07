{
  description = "9oclock";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs =
    { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
    in
    {
      packages.${system}.default = pkgs.stdenv.mkDerivation {
        pname = "9oclock";
        version = "0.1.0";

        src = pkgs.lib.fileset.toSource {
          root = ./.;
          fileset = pkgs.lib.fileset.unions [
            ./Makefile
            ./main.c
            ./shm.c
            ./shm.h
            ./stb_image.h
            ./assets
          ];
        };

        nativeBuildInputs = with pkgs; [
          pkg-config
          wayland-scanner
          xxd
        ];

        buildInputs = with pkgs; [
          wayland
          wayland-protocols
        ];

        buildPhase = ''
          make
        '';

        installPhase = ''
          mkdir -p $out/bin
          cp build/9oclock $out/bin/
        '';

        meta.mainProgram = "9oclock";
      };

      devShells.${system}.default = pkgs.mkShell {
        inputsFrom = [ self.packages.${system}.default ];

        packages = with pkgs; [
          gdb
        ];
      };

    };
}
