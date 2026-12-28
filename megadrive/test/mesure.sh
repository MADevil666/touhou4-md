#!/bin/bash
# bash test/mesure.sh [STADE:RANG[:PERSO] ...] : images perdues sur des niveaux entiers (par defaut tous, Normal et Lunatic), resultats dans test/res/mesure ; huit emulateurs au plus
P=$(cd "$(dirname "$0")/.." && pwd); W=$(cygpath -m "$P"); BIZ=${BIZHAWK:-$HOME/Touhou5/tools/bizhawk}; O=$P/test/res/mesure
mkdir -p "$O"; python "$W/test/addr.py" >/dev/null; cp "$P/test/addr.lua" "$O/"; cd "$BIZ" || exit 1
L=${@:-7:1 6:1 6:3 4:1:2 4:3 3:3 5:3 2:3 1:3 5:1 4:1 3:1 2:1 1:1}
for c in $L; do IFS=: read -r s g p <<<"$c"; t=${c//:/_}
  while [ $(jobs -rp | wc -l) -ge 8 ] || [ $(tasklist //FI 'IMAGENAME eq EmuHawk.exe' 2>/dev/null | grep -c EmuHawk) -ge 8 ]; do sleep .5; done
  sed "s#\./SaveRAM#$W/test/res/mesure/sav_$t#" "$P/test/cfg.ini" > "$O/$t.ini"; rm -f "$O/$t.txt"
  TAG=$t STADE=$s RANG=$g PERSO=${p:-0} TESTDIR="$W/test/res/mesure/" timeout 400 ./EmuHawk.exe --config="$W/test/res/mesure/$t.ini" --lua="$W/test/mesure.lua" "${ROM:-$W/mdt4.bin}" >/dev/null 2>&1 & sleep .3
done; wait; python "$W/test/mesure.py" "$W/test/res/mesure"
