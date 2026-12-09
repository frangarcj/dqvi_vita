#!/bin/bash
# Coverage smoke tests: runs every tools/coverage/<name>.warp (WarpTest script, see game/WarpTest.hpp) one after the other in Vita3K (muted, one emulator at a time),
# keeps screenshots + log extracts in build/coverage/<name>/ and prints a one-line verdict per scenario (counts of STUB / UNPORTED / ERR / DABT / NULL (null-page accesses) / fatal).
#   (the run may queue behind other agents on /tmp/v3k-machine.lock for minutes: QUEUE_TIMEOUT seconds, default 3000, bounds queue + run)
#   tools/coverage_run.sh [name ...]       (default: all)       header lines of a .warp:  `#shots 450,650`  `#dur 60`  `#input <script file>`  `#cfg k=v;k=v`
set -u
HERE=$(cd "$(dirname "$0")/.." && pwd)
FS=/Users/frangar/Fun/vita3k/build/macos/bin/portable/fs/ux0/data/dqvi
SLOT=${SLOT:-$(grep -s "^DQVIN_SLOT:" "$HERE/build/CMakeCache.txt" | cut -d= -f2)}; SLOT=${SLOT:-1}
OUT=$HERE/build/coverage; mkdir -p "$OUT"
# one coverage_run per build dir (they share ux0:data/dqvi/warp<slot>.on and build/dqvin.log)
until mkdir "$OUT/.lock" 2>/dev/null; do O=$(cat "$OUT/.lock/pid" 2>/dev/null); [ -n "$O" ] && ! kill -0 "$O" 2>/dev/null && rm -rf "$OUT/.lock"; sleep 3; done
echo $$ > "$OUT/.lock/pid"; trap 'rm -rf "$OUT/.lock"' EXIT
NAMES=("$@"); [ ${#NAMES[@]} -eq 0 ] && NAMES=($(cd "$HERE/tools/coverage" && ls *.warp | sed 's/\.warp$//'))
for n in "${NAMES[@]}"; do
  W=$HERE/tools/coverage/$n.warp
  SHOTS=$(sed -n 's/^#shots //p' "$W" | head -1); SHOTS=${SHOTS:-450,650}
  DUR=$(sed -n 's/^#dur //p' "$W" | head -1); DUR=${DUR:-60}
  INP=$(sed -n 's/^#input //p' "$W" | head -1)
  CFG=$(sed -n 's/^#cfg //p' "$W" | head -1)          # extra dqvin<slot>.cfg lines, `;` separated (e.g. `#cfg gold=5000;nodamage=1`)
  grep -v '^#shots\|^#dur\|^#input\|^#cfg' "$W" > "$FS/warp$SLOT.on"
  if [ -n "$INP" ]; then export INPUT_SCRIPT="$HERE/tools/coverage/$INP"; else unset INPUT_SCRIPT; fi
  rm -rf "$OUT/$n"; mkdir -p "$OUT/$n"
  if [ -n "$CFG" ]; then export CFG_EXTRA="${CFG//;/\\n}"; else unset CFG_EXTRA; fi
  VITA3K_MUTE=1 timeout ${QUEUE_TIMEOUT:-3000} "$HERE/tools/run_vita3k.sh" "$DUR" "$SHOTS" > "$OUT/$n/run.out" 2>&1
  cp "$HERE"/build/shots/* "$OUT/$n/" 2>/dev/null
  L=$HERE/build/dqvin.log
  grep -v '^\[INF\] F[0-9]\|PadFocus live' "$L" > "$OUT/$n/dqvin.log" 2>/dev/null     # whole log of the scenario (per-frame packet lines dropped)
  sed -n '/WarpTest/,$p' "$L" | grep -E "STUB|UNPORTED|\[ERR\]|\[FTL\]|\[WRN\]" | sort | uniq -c > "$OUT/$n/issues.txt"
  grep -E "map_name|WarpTest" "$L" | cut -c1-140 > "$OUT/$n/maps.txt"
  D=$(grep -c "DABT" "$HERE/build/vita3k-run.log")
  # Vita3K may continue after a null-page access that would crash on a Vita.
  Z=$(grep -cE "handle_access_violation.*Address=0x[0-9a-fA-F]{1,3}$" "$HERE/build/vita3k-run.log")
  S=$(grep -c "STUB" "$OUT/$n/issues.txt"); U=$(grep -c "UNPORTED" "$OUT/$n/issues.txt")
  E=$(grep -c "\[ERR\]\|\[FTL\]" "$OUT/$n/issues.txt"); N=$(ls "$OUT/$n" | grep -c jpg); F=$(grep -c "^\[INF\] F[0-9]" "$L")
  echo "$n: shots=$N frames=$F DABT=$D NULL=$Z STUB=$S UNPORTED=$U ERR=$E"
done
rm -f "$FS/warp$SLOT.on"
