{
  description = "libmaszyna development environment";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs = { self, nixpkgs }:
    let
      supportedSystems = [ "x86_64-linux" "aarch64-linux" ];
      forAllSystems = nixpkgs.lib.genAttrs supportedSystems;
      pkgsFor = system: nixpkgs.legacyPackages.${system};
    in
    {
      devShells = forAllSystems (system:
        let
          pkgs = pkgsFor system;
          godotDoubleWrapper = pkgs.writeShellScriptBin "godot-double" ''
            if command -v godot >/dev/null 2>&1; then
              exec godot "$@"
            else
              echo "Error: 'godot' binary not found in PATH" >&2
              exit 1
            fi
          '';
        in
        {
          default = pkgs.mkShell {
            packages = with pkgs; [
              gnumake
              cmake
              ninja
              ccache
              pkg-config
              gcc
              util-linux
              curl
              zip
              unzip
              git
              python3
              scons
              llvmPackages_22.clang-tools
              godotDoubleWrapper
            ];

            shellHook = ''
              export MAKEFLAGS="SHELL=bash ''${MAKEFLAGS:-}"

              if command -v godot >/dev/null 2>&1; then
                export GODOT="''${GODOT:-godot}"
              fi
            '';
          };
        });
    };
}
