#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/../.."
d=${DEVKITPRO:-/opt/devkitpro}
arm=${DEVKITARM:-$d/devkitARM}
cc=$arm/bin/arm-none-eabi-gcc
b=build/ctr
mkdir -p "$b"
flags=(-std=gnu17 -O2 -fwrapv -fno-strict-aliasing -Wno-error=incompatible-pointer-types -funsigned-char -marm -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -fPIC -ffunction-sections -fdata-sections -D__3DS__ -DOE_CTR_FAST_RENDER -DOE_SCENE_DETAIL -DOE_CTR_PRESENTATION -DOE_STANDALONE_BRIDGE -DOE_NO_SPRITE_SHADOWS -DGAME_OE2=1 -Isrc/engine/src -Isrc/engine/src/oe2 -Isrc/host -I"$d/libctru/include" -I"$d/portlibs/3ds/include")
objs=()
for f in src/engine/src/{bar,pmd,qcelp,moddata,main}.c src/engine/src/oe2/*.c src/host/{lighting,presentation,standalone_bridge}.c src/ctr/*.c; do
 o=$b/$(basename "${f%.c}").o
 "$cc" "${flags[@]}" -c "$f" -o "$o"
 objs+=("$o")
done
"$cc" "${flags[@]}" -specs=3dsx.specs -Wl,--gc-sections "${objs[@]}" -L"$d/libctru/lib" -L"$d/portlibs/3ds/lib" -lz -lctru -lm -o "$b/OrcsElves2.elf"
"$d/tools/bin/3dsxtool" "$b/OrcsElves2.elf" "$b/OrcsElves2.3dsx"
