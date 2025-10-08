{
  description = "Flake to manage transaction-level modeling tests";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs?ref=nixos-unstable";
  };

  outputs = { self, nixpkgs }:
  let
    system = "x86_64-linux";
    pkgs = import nixpkgs { inherit system; };

    # Define your combined development dependencies.
    softwareDeps = with pkgs; [
      systemc
    ];
  in {
    devShells = {
      "${system}" = {
        default = pkgs.mkShell {
          buildInputs = softwareDeps;
        };
      };
    };
  };
}