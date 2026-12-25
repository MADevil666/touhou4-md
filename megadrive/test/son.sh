#!/bin/bash
# bash test/son.sh dossier morceau:images ... : enregistre les musiques par la salle de musique (deux emulateurs a la fois, MAX=n) puis les compare aux partitions (test/son.py ; SON=0 : enregistre seulement). BRUT=1 : son non filtre
P=$(cd "$(dirname "$0")/.." && pwd); W=$(cygpath -m "$P"); BIZ=${BIZHAWK:-$HOME/Touhou5/tools/bizhawk}; mkdir -p "$1" "$P/test/res/son"; O=$(cygpath -ma "$1"); shift
python "$W/test/addr.py" >/dev/null; cp "$P/test/addr.lua" "$P/test/res/son/"; cd "$BIZ" || exit 1
for m in "$@"; do n=${m%:*}; while [ $(jobs -rp | wc -l) -ge ${MAX:-2} ]; do wait -n; done; until [ $(tasklist //FI 'IMAGENAME eq EmuHawk.exe' 2>/dev/null | grep -c EmuHawk) -lt 8 ]; do sleep 1; done
  mkdir -p "$O/$n"; rm -f "$O/$n/$n.wav"; sed "s#\./SaveRAM#$W/test/res/son/sav_$n#" "$P/test/cfg.ini" > "$P/test/res/son/cfg_$n.ini"; [ -z "$BRUT" ] || sed -i 's/"Filter": 1,/"Filter": 0,/; s/"GenesisFMSoundChip": 0/"GenesisFMSoundChip": 1/' "$P/test/res/son/cfg_$n.ini"
  MODE=$n TESTDIR=$W/test/res/son/ timeout 110 ./EmuHawk.exe --config=$W/test/res/son/cfg_$n.ini --dump-type=wave --dump-name=$O/$n/$n.wav --dump-close --dump-length=${m#*:} --lua=$W/test/son.lua $W/mdt4.bin >/dev/null 2>&1 &
done; wait
[ "$SON" = 0 ] || for m in "$@"; do python "$W/test/son.py" "$O/${m%:*}" & done; wait
