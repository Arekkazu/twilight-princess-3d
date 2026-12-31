#!/bin/sh
# The Old 3DS test as a CIA: nix-shell --run Tools/3ds/build_old3ds_cia.sh
# Its own title (0xD5E31), so it replaces nothing: 0xD0510 is the release, 0xD0530 Wind
# Waker 3D. No game data inside.
set -eu
cd "$(dirname "$0")/../.."
build=Build/old3ds
python3 Tools/3ds/build_public.py --profile game --build-dir "$build" --jobs "${JOBS:-$(nproc)}" \
    --cmake-option=-DDUSK_PICA_GAME_DRAW=ON --cmake-option=-DDUSK_OLD3DS=ON \
    --cmake-option=-DDUSK_ACTORS_FOR_SIZE=ON --cmake-option=-DDUSK_NATIVE_O2=ON
# 80 MB: in the 96 MB mode the HOME Menu itself runs out of memory and crashes.
python3 -I Tools/3ds/memory_budget.py "$build/dusklight-native.elf" --region 83886080 \
    --rsf Source/platforms/3ds/dusklight-startup.rsf
sed -e 's/SystemMode: 64MB/SystemMode: 80MB/' -e 's/UniqueId: 0xD0510/UniqueId: 0xD5E31/' \
    -e 's/CTR-P-DKDG/CTR-P-DKDO/' -e 's/MaxCpu: 0xFF/MaxCpu: 0x9E/' -e 's/EnableCompress: true/EnableCompress: false/' \
    Source/platforms/3ds/dusklight-startup.rsf > "$build/old3ds.rsf"
makerom -f cia -target t -o "$build/twilight-old3ds-test.cia" -elf "$build/dusklight-native.elf" \
    -rsf "$build/old3ds.rsf" -icon "$build/dusklight-native.smdh" -banner assets/3ds/banner.bnr
ls -l "$build/twilight-old3ds-test.cia"
