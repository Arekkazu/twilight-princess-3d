# Everything the game's build needs, without installing anything on the system.
# The Old 3DS test: nix-shell --run Tools/3ds/build_old3ds_cia.sh
{ pkgs ? import <nixpkgs> { } }:
let
  # devkitPro publishes devkitARM, libctru, Citro3D and its tools as one image.
  devkitARM = pkgs.stdenv.mkDerivation {
    name = "devkitARM-20260610";
    src = pkgs.dockerTools.pullImage {
      imageName = "devkitpro/devkitarm";
      imageDigest = "sha256:116afba8df8453961de2936ffab20dd441edf4d682856c1ec8b0e53d7ed0bbf5";
      hash = "sha256-TPPrxVCAy3qNEUOCnhI2uXfeKcQ8wG+dIPACfXDwkE0=";
      finalImageName = "devkitpro/devkitarm";
      finalImageTag = "20260610";
    };
    nativeBuildInputs = [ pkgs.autoPatchelfHook pkgs.jq ];
    buildInputs = [ pkgs.stdenv.cc.cc.lib pkgs.ncurses pkgs.zlib ];
    # Host tools of other consoles may want libraries that this build never loads.
    autoPatchelfIgnoreMissingDeps = true;
    dontUnpack = true;
    dontStrip = true; # The ARM libraries are not the host's to strip.
    dontPatchShebangs = true;
    installPhase = ''
      mkdir image $out
      tar -xf $src -C image
      for layer in $(jq -r '.[0].Layers[]' image/manifest.json); do
        tar -xf image/$layer -C $out --wildcards 'opt/devkitpro/devkitARM*' 'opt/devkitpro/libctru*' \
          'opt/devkitpro/tools*' 'opt/devkitpro/portlibs/3ds*' 2>/dev/null || true
      done
      test -x $out/opt/devkitpro/devkitARM/bin/arm-none-eabi-g++
    '';
  };
  # The other half of the repository that nixpkgs already builds ctrtool from.
  makerom = pkgs.ctrtool.overrideAttrs (final: _: {
    pname = "makerom";
    sourceRoot = "${final.src.name}/makerom";
    installPhase = "install -Dm755 bin/makerom $out/bin/makerom";
  });
in
pkgs.mkShellNoCC {
  packages = [ makerom pkgs.cmake pkgs.python3 ];
  DEVKITPRO = "${devkitARM}/opt/devkitpro";
  DEVKITARM = "${devkitARM}/opt/devkitpro/devkitARM";
}
