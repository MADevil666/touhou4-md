#!/bin/bash
# bash mk.sh : compile -> mdt4.bin, n'affiche que les erreurs et avertissements
cd "$(dirname "$0")"; export GDK=${GDK:-$(cygpath -m "$HOME")/Touhou5/tools/sgdk}
"$GDK/bin/make.exe" -f "$GDK/makefile.gen" -j8 release > out/make.txt 2>&1; e=$?; sed 's/\x1b\[[0-9;]*[mK]//g' out/make.txt | grep -E "[Ee]rror|undefined|warning" | cut -c1-230 | head -${1:-50}
[ $e = 0 ] && cp out/rom.bin mdt4.bin && ls -l mdt4.bin
