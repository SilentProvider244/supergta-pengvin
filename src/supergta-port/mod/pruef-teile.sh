#!/bin/bash
# Einzelpruefungen ohne Spiel. ./pruef-teile.sh
cd "$(dirname "$0")"; T=$(mktemp -d); F="-DPLUG=\"plug.c\" -std=gnu17 -g -O1 -w -fno-strict-aliasing"; r=0
gcc $F -o $T/l ladertest.c -lpthread -ldl -lm && $T/l || r=1
gcc $F -fsanitize=address,undefined -fno-sanitize=alignment,shift -o $T/la ladertest.c -lpthread -ldl -lm && ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 $T/la > $T/a 2>&1 || r=1; grep -E "ERROR|runtime error|FEHL|bestanden|BESTANDEN" $T/a
gcc $F -fsanitize=thread -o $T/t tafeltest.c -lpthread -ldl -lm && $T/t > $T/o 2>&1 || r=1; grep -vE "^ |^$|^=" $T/o | sort | uniq -c | sort -rn | head -14; echo "Datenwettlaeufe: $(grep -c 'WARNING: ThreadSanitizer: data race' $T/o)"; grep -A3 "data race" $T/o | grep "#0" | sort | uniq -c | head -12
S=${VISE_SDK:?folder vise-bridge/sdk}; g++ -DBREIT=\"${BREIT:-vhthunk.cpp}\" -std=c++20 -O1 -g -w -I$S/compat/vicehook -I$S/compat -I$S/include -Wl,--unresolved-symbols=ignore-all -o $T/b breittest.cpp && $T/b || r=1
gcc $F -o $T/p ../../gemeinsam/polizeitest.c && $T/p || r=1; exit $r
