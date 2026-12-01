{
  description = "Yosys plugin development environment";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    openxc7.url = "github:openXC7/toolchain-nix";
  };

  outputs = {
    self,
    nixpkgs,
    openxc7,
  }: let
    system = "x86_64-linux";
    pkgs = import nixpkgs {inherit system;};
  in {
    devShells.${system}.default = pkgs.mkShell {
      inputsFrom = [openxc7.devShell.${system}];
      packages = with pkgs; [
        yosys
        gcc
        gnumake
        pkg-config
        readline
        zlib
      ];

      buildInputs = with pkgs; [
        readline
        zlib
      ];
    };
  };
}
