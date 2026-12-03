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
                # 用于在 postInstall 中引用源码树（Nix 求值期即可确定其 store 路径）
                srcPath = ./.;
                buildInputs = with pkgs.kdePackages; [
                    qtbase
                    kcoreaddons
                    ksystemstats
                ];
            in
            {
                packages = rec {
                    bcachefs_ksystemstats_plugin = pkgs.stdenv.mkDerivation {
                        pname = "bcachefs_ksystemstats_plugin";
                        version = "0.1.0";
                        src = srcPath;

                        nativeBuildInputs = with pkgs; [
                            cmake
                            ninja
                            pkg-config
                            qt6.wrapQtAppsHook
                        ];
                        inherit buildInputs;

                        cmakeFlags = [
                            "-DCMAKE_BUILD_TYPE=Release"
                            "-DCMAKE_INSTALL_PREFIX=${placeholder "out"}"
                        ];

                        meta = {
                            homepage = "https://github.com/neila-a/Bcachefs_KSystemStats_Plugin";
                            license = pkgs.lib.licenses.gpl3Plus;
                            platforms = pkgs.lib.platforms.linux;
                        };
                    };
                    default = bcachefs_ksystemstats_plugin;
                };

                devShells.default = pkgs.mkShell {
                    packages = with pkgs; [
                        cmake
                        ninja
                        pkg-config
                        kdePackages.kde-dev-scripts
                    ] ++ buildInputs;

                    inputsFrom = [ self.packages.${system}.default ];
                };
            }
        );
}
