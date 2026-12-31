#!/bin/bash
# Builds the port layer into an unpacked release. Usage: VISE_SDK=PATH/vise-bridge/sdk ./build.sh PATH/TO/supergta
# The SDK is in https://git.gtahub.st/pengvin-community/pengvin-community-mods (vise-bridge/sdk). Needs gcc, g++ and Vulkan headers.
set -e; cd "$(dirname "$0")"; Z=$(realpath "${1:?folder of the unpacked release}"); S=$(realpath "${VISE_SDK:?folder vise-bridge/sdk}"); cd src/supergta-port/mod; T=$(mktemp -d); mkdir -p "$Z/plug"
F="-shared -fPIC -fvisibility=hidden -O1 -fno-strict-aliasing -w -include glibc-alt.h"; L="-Wl,-z,noexecstack -Wl,--no-undefined -static-libgcc"
g++ -std=c++20 -fPIC -fvisibility=hidden -O1 -w -fno-exceptions -fno-rtti -include glibc-alt.h -I"$S/compat/vicehook" -I"$S/compat" -I"$S/include" -c vhthunk.cpp -o "$T/vhthunk.o"
gcc -std=gnu17 $F -o "$T/plug.so" plug.c "$T/vhthunk.o" $L -lpthread -ldl -lm; strip "$T/plug.so"
gcc -std=gnu17 $F -o "$Z/libsupergta.so" supergta.c $L -ldl; strip "$Z/libsupergta.so"
for p in fov gore guard view; do cp "$T/plug.so" "$Z/plug/superman_$p.so"; done; echo "done: $Z"
