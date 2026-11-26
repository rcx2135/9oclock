
{
  description = "9oclock";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
    in {
      packages.${system}.default = pkgs.stdenv.mkDerivation {
        pname = "9oclock";
        version = "0.1.0";

        src = ./.;

        buildPhase = ''
          $CC main.c -o 9oclock
        '';

        installPhase = ''
          mkdir -p $out/bin
          cp 9oclock $out/bin/
        '';

        meta.mainProgram = "9oclock";
      };

      devShells.${system}.default = pkgs.mkShell {
        packages = with pkgs; [
          gcc
          wayland
        ];
      };
    };
}
