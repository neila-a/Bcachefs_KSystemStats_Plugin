{
    description = "A plugin for KSystemStats that adds sensors which can not only read information about an entire Bcachefs volume, but also read information about each individual device.";

    inputs = {
        #nixpkgs.url = "github:NixOS/nixpkgs";
        nixpkgs.url = "git+https://mirrors.nju.edu.cn/git/nixpkgs.git?ref=nixpkgs-unstable&shallow=1";
        #flake-utils.url = "github:numtide/flake-utils";
        flake-utils.url = "https://gh-proxy.org/https://github.com/numtide/flake-utils/archive/refs/heads/master.zip";
    };

    outputs =
        {
            self,
            nixpkgs,
            flake-utils,
        }:
        flake-utils.lib.eachDefaultSystem (
            system:
            let
                pkgs = import nixpkgs {
                    inherit system;
                };
                bcachefs-tools = pkgs.fetchgit {
                    url = "https://gh-proxy.org/https://github.com/koverstreet/bcachefs-tools.git";
                    rev = "1098e5d778ef5c0be68f4350aa1c032a88668723";
                    hash = "sha256-H8uzTohV30NU1wYhr/WXN76g1zDqGEzRE5QZcmcM7Jc=";
                };
                buildInputs = with pkgs.kdePackages; [
                    qtbase
                    kcoreaddons
                    ki18n
                    ksystemstats
                ];
            in
            {
                packages = rec {
                    bcachefs_ksystemstats_plugin = pkgs.clangStdenv.mkDerivation {
                        pname = "bcachefs_ksystemstats_plugin";
                        version = "0.1.0";
                        src = pkgs.lib.cleanSourceWith {
                          src = ./.;
                          filter = path: type:
                            let
                              name = builtins.baseNameOf path;
                            in
                            ! (
                              type == "directory"
                              && (name == ".git" || name == "build" || name == ".cache" || name == ".direnv" || name == ".codebuddy")
                            )
                            && ! (type == "symlink" && name == "result");
                        };

                        nativeBuildInputs = with pkgs; [
                            cmake
                            ninja
                            pkg-config
                            clang-tools
                            gettext
                            qt6.wrapQtAppsHook
                        ];
                        inherit buildInputs;

                        cmakeFlags = [
                            "-DCMAKE_BUILD_TYPE=Release"
                            "-DCMAKE_INSTALL_PREFIX=${placeholder "out"}"
                            "-DBCACHEFS_TOOLS_DIR=${bcachefs-tools}"
                            "-DCMAKE_CXX_COMPILER_CLANG_SCAN_DEPS=${pkgs.clang-tools}/bin/clang-scan-deps"
                        ];

                        meta = {
                            homepage = "https://github.com/neila-a/Bcachefs_KSystemStats_Plugin";
                            license = pkgs.lib.licenses.gpl3Plus;
                            platforms = pkgs.lib.platforms.linux;
                        };
                    };
                    default = bcachefs_ksystemstats_plugin;
                };

                devShells.default = (pkgs.mkShell.override { stdenv = pkgs.clangStdenv; }) {
                    packages = with pkgs; [
                        cmake
                        ninja
                        pkg-config
                        clang-tools
                        kdePackages.kde-dev-scripts
                    ] ++ buildInputs;

                    shellHook = ''
                        export BCACHEFS_TOOLS_DIR=${bcachefs-tools}
                    '';
                    inputsFrom = [ self.packages.${system}.default ];
                };
            }
        );
}
