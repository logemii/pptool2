{
  description = "pptool2 (SDL version)";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs/nixos-25.11";
  };

  outputs = { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
    in {

    defaultPackage.${system} =
      pkgs.stdenv.mkDerivation {
        name = "pptool2";
        src = self;
        nativeBuildInputs = with pkgs; [ sdl3 sdl3-image gnumake gcc ];
        buildInputs = with pkgs; [ sdl3 sdl3-image ];
        buildPhase = "make setup; make buildRelease";
        installPhase = "mkdir -p $out/bin; install -t $out/bin dist/pptool2";
      };

    devShells.${system}.default = pkgs.mkShell {
      packages = with pkgs; [ sdl3 sdl3-image bear clang-tools gdb ];
    };
  };
}

