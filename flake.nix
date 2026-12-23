# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: LGPL-2.1-or-later

{
  description = "QML components shared by the Phosphor apps";

  # The same nixpkgs as the flake.lock of the apps, so all build against one Qt.
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs =
    { self, nixpkgs }:
    let
      inherit (nixpkgs) lib;
      supportedSystems = [
        "x86_64-linux"
        "aarch64-linux"
      ];
      forAllSystems = f: lib.genAttrs supportedSystems (system: f nixpkgs.legacyPackages.${system});

      # project(PhosphorComponents VERSION x.y.z) in CMakeLists.txt is the one
      # source of the version.
      version =
        let
          m = builtins.match ".*project\\(PhosphorComponents VERSION ([0-9.]+).*" (builtins.readFile ./CMakeLists.txt);
        in
        if m == null then throw "no project(PhosphorComponents VERSION ...) in CMakeLists.txt" else builtins.head m;

      package =
        pkgs:
        pkgs.callPackage ./nix/package.nix {
          inherit version;
          src = self;
        };
    in
    {
      packages = forAllSystems (pkgs: {
        phosphor-components = package pkgs;
        default = package pkgs;
      });

      # `nix flake check` builds the module and phosphor-libs under it, and
      # runs the whole test suite, phosphor-libs' included.
      # The check is the package: the package runs the tests when it builds.
      # Then `nix build` installs the build that passed them, and CI builds
      # it once, not twice.
      checks = forAllSystems (pkgs: {
        tests = package pkgs;
      });

      devShells = forAllSystems (
        pkgs:
        let
          pkg = package pkgs;
        in
        {
          default = pkgs.mkShell {
            inputsFrom = [
              pkg
              pkg.passthru.phosphorLibs
            ];
            packages = [
              pkgs.ccache
              pkgs.clang-tools
            ];
          };
        }
      );

      formatter = forAllSystems (pkgs: pkgs.nixfmt-rfc-style);
    };
}
