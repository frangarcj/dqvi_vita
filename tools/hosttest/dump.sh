#!/bin/bash
# Host build of FldObject with DQVI_HOST_DUMP (object table + XZ floor raster, see FldObject.cpp) and a run over one map:
#   tools/hosttest/dump.sh <pack_dir> map/c/c01u/in/c01uf1 2>&1 | grep -E "^R |^OBJ|^SUB"
# Raster rows = z ascending (z = row - 80), columns = x ascending (x = col - 80), 1 unit per cell; 0..8 = submeshes of object 0, # = other objects, . = no floor geometry.
set -e
HERE=$(cd "$(dirname "$0")/../.." && pwd); OUT=${TMPDIR:-/tmp}/dqvi-hostdump; mkdir -p "$OUT"
SRC="$HERE/source/engine/math.cpp $HERE/source/engine/object.cpp $HERE/source/engine/coroutine.cpp $HERE/source/engine/statics.cpp $HERE/source/engine/engine_core.cpp $HERE/source/engine/pack_glue.cpp $HERE/source/engine/stubs.cpp $HERE/source/engine/components.cpp $HERE/source/engine/colliders.cpp $HERE/source/engine/animation.cpp $HERE/source/engine/selftest.cpp $HERE/source/engine/renderer.cpp $HERE/source/engine/shaders.cpp $HERE/source/engine/assets_gl.cpp $HERE/source/engine/textmesh.cpp $HERE/source/game/FldObject.cpp $HERE/source/game/FbxObject.cpp $HERE/tools/hosttest/host_backend.cpp $HERE/tools/hosttest/host_main.cpp $HERE/tools/hosttest/layout_stub.cpp"
clang -c -g -O1 -I"$HERE/source" "$HERE/source/pack/dqvi_pack.c" -o "$OUT/dqvi_pack.o"
clang++ -std=c++20 -g -O1 -DDQVI_HOST_DUMP -DDEBUG_SOLOADER -Wno-psabi -DDQVI_DEV_TOOLS -I"$HERE/source" -I"$HERE/include" -I"$HERE/tools/hosttest/shim" $SRC "$OUT/dqvi_pack.o" -o "$OUT/dump"
"$OUT/dump" "$1" --fld "${@:2}"
