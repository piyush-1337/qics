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
      inherit (pkgs) lib;
      dependencies = builtins.fromJSON (builtins.readFile ./dependencies.json);
      sourceDirs = lib.mapAttrs (name: pin:
        pkgs.runCommand "${name}-source" { archive = pkgs.fetchurl { inherit (pin) url sha256; }; } ''
          mkdir -p "$out"
          tar -xzf "$archive" --strip-components=1 -C "$out"
        ''
      ) dependencies;

      qics = pkgs.gcc16Stdenv.mkDerivation {
        pname = "qics";
        version = "0-unstable";
        src = lib.fileset.toSource {
          root = ./.;
          fileset = lib.fileset.unions [ ./CMakeLists.txt ./dependencies.json ./src ./tests ];
        };
        nativeBuildInputs = [ pkgs.cmake pkgs.ninja ];
        cmakeBuildType = "Release";
        cmakeFlags = [ "-DFETCHCONTENT_FULLY_DISCONNECTED=ON" ]
          ++ lib.mapAttrsToList (name: source: "-DFETCHCONTENT_SOURCE_DIR_${lib.toUpper name}=${source}") sourceDirs;
        doCheck = true;
        meta.mainProgram = "qics";
      };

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
      packages.${system}.default = qics;
      checks.${system}.qics = qics;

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
