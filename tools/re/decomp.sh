#!/bin/bash
# Usage: tools/re/decomp.sh <lib> <out_file> <target>...
#   lib:    dq6core | sdlib | main | sqmkex
#   target: exact symbol name | ~substring (matches demangled names) | 0xADDR (Ghidra address) | xref:SYMBOL
#   DISASM=1 tools/re/decomp.sh ...  uses Disasm.java instead (targets: name | 0xADDR | 0xA-0xB; ARM words are printed raw).
# NOTE: Ghidra image base is +0x10000 vs readelf/so_util offsets (Ghidra 0x6e2268 == .so offset 0x6d2268).
# One shared project, no per-agent copies (disk is tight): work/re/proj_game holds libdq6core.so only
# (created with: analyzeHeadless work/re/proj_game dqv -import work/re/bin/libdq6core.so).
# Ghidra locks a project while a process has it open, so concurrent callers queue on a mkdir lock.
# libsdlib_android.so / libmain.so / libsqmkex.so are byte-identical to DQ5's: those are decompiled from a one-time shared copy of the
# DQ5 project (work/re/proj_dq5libs), created on first use from the read-only /Users/frangar/Fun/dqv/re/proj_game.
LIB=$1; OUT=$2; shift 2
SCRIPT=Decompile.java; [ -n "${DISASM:-}" ] && SCRIPT=Disasm.java
ROOT=/Users/frangar/Fun/dqvi
DIR=$ROOT/work/re
case $LIB in
  dq6core) PD=$DIR/proj_game; PROG=libdq6core.so ;;
  dq5core) PD=$DIR/proj_dq5libs; PROG=libdq5core.so ;;   # the DQ5 reference binary, for diffing
  sdlib)   PD=$DIR/proj_dq5libs; PROG=libsdlib_android.so ;;
  main)    PD=$DIR/proj_dq5libs; PROG=libmain.so ;;
  sqmkex)  PD=$DIR/proj_dq5libs; PROG=libsqmkex.so ;;
  *) echo "unknown lib $LIB"; exit 1 ;;
esac
if [ "$PD" = "$DIR/proj_dq5libs" ] && [ ! -f "$PD/dqv.gpr" ]; then
  mkdir -p "$PD" && cp -R /Users/frangar/Fun/dqv/re/proj_game/. "$PD/" && rm -f "$PD"/*.lock*
fi
[ -f "$PD/dqv.gpr" ] || { echo "Ghidra project $PD not ready"; exit 1; }
LOCK=$PD/.decomp.lock
until mkdir "$LOCK" 2>/dev/null; do
  O=$(cat "$LOCK/pid" 2>/dev/null); [ -n "$O" ] && ! kill -0 "$O" 2>/dev/null && rm -rf "$LOCK"; sleep 2
done
echo $$ > "$LOCK/pid"; trap 'rm -rf "$LOCK"' EXIT
mkdir -p "$(dirname "$OUT")"
ABS="$(cd "$(dirname "$OUT")" && pwd)/$(basename "$OUT")"
/opt/homebrew/Cellar/ghidra/12.2/libexec/support/analyzeHeadless "$PD" dqv -process "$PROG" -noanalysis -readOnly \
  -scriptPath $ROOT/tools/re -postScript $SCRIPT "$ABS" "$@" > "$ABS.log" 2>&1
grep -c "=====\|^0" "$ABS" 2>/dev/null || { echo "failed, see $ABS.log"; tail -5 "$ABS.log"; }
