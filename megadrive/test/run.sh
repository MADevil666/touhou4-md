#!/bin/bash
# bash test/run.sh mode[:suffixe[:VAR=val,VAR=val]] ...   modes : niveau reel mid boss bombe mort (voir run.lua) ; six emulateurs au plus a la fois
P=$(cd "$(dirname "$0")/.." && pwd); W=$(cygpath -m "$P"); BIZ=${BIZHAWK:-$HOME/Touhou5/tools/bizhawk}
python "$W/test/addr.py" >/dev/null; mkdir -p "$P/test/res"; cp "$P/test/addr.lua" "$P/test/res/"; cd "$BIZ" || exit 1
L=${@:-niveau reel mid boss bombe mort}
for j in $L; do IFS=: read -r m c v <<<"$j"; c=${c:-0}; t=$m$c; while [ $(jobs -rp | wc -l) -ge 6 ]; do wait -n; done
  until [ $(tasklist //FI 'IMAGENAME eq EmuHawk.exe' 2>/dev/null | grep -c EmuHawk) -lt 8 ]; do sleep 1; done      # huit au total, autres sessions comprises
  rm -f "$P/test/res/$t.txt" "$P/test/res/${t}_"*.png; sed "s#\./SaveRAM#$W/test/res/sav_$t#" "$P/test/cfg.ini" > "$P/test/res/cfg_$t.ini"
  env ${v//,/ } MODE=$m CHAR=$c TESTDIR="$W/test/res/" timeout ${T:-75} ./EmuHawk.exe --config="$W/test/res/cfg_$t.ini" --lua="$W/test/run.lua" "${ROM:-$W/mdt4.bin}" >/dev/null 2>&1 & sleep .4
done; wait
for j in $L; do IFS=: read -r m c v <<<"$j"; echo "== $j"; cat "$P/test/res/$m${c:-0}.txt" || echo "PAS DE RESULTAT"; done
