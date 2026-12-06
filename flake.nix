{
  description = "Quantum Incremental Circuit Simulation development environment";

  inputs.nixpkgs = {
    type = "github";
    owner = "NixOS";
    repo = "nixpkgs";
    ref = "nixpkgs-unstable";
  };

  outputs =
    { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = nixpkgs.legacyPackages.${system};

      clice = pkgs.stdenv.mkDerivation {
        pname = "clice";
        version = "1.0.0";

        src = pkgs.fetchurl {
          url = "https://github.com/clice-io/clice/releases/download/v1.0.0/clice-1.0.0.x86_64-unknown-linux-gnu.tar.gz";
          hash = "sha256-ndGBqsnIHK52slXpU9ohyeYD/FtAZEfrJsler2ftlpo=";
        };

        nativeBuildInputs = [ pkgs.autoPatchelfHook ];
        buildInputs = [ pkgs.stdenv.cc.cc.lib ];

        installPhase = ''
          mkdir -p $out
          cp -r bin lib $out/
          if [ -f clice.toml ]; then
            cp clice.toml $out/
          fi
        '';

        meta = {
          description = "Next-generation C++ language server built on LLVM/Clang";
          homepage = "https://github.com/clice-io/clice";
          mainProgram = "clice";
        };
      };

    in
    {

      devShells.${system}.default = pkgs.mkShell {
        CXX = "${pkgs.gcc16}/bin/g++";
        CMAKE_GENERATOR = "Ninja";
        hardeningDisable = [ "all" ];
        packages = with pkgs; [
          gcc16

          cmake
          ninja

          clice
          llvmPackages_23.clang-tools
        ];
      };
    };
}
