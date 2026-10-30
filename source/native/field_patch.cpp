// native/field_patch.cpp -- widen the world-map tile block of libdq6core for the landscape layout (docs/arch-dq5/07_LANDSCAPE.md §8).
//
// DQ6 re-derivation (Ghidra, libdq6core.so; Ghidra address = .so vaddr + 0x10000).  The host mesh (Field.cs) is a fixed grid of quads; the native side only
//   (a) tells the host where the grid's first tile is (fld::FieldData::drawBlock -> set_field_mesh -> packet 30: position x = (baseX - 4) * 16, z = (5 - baseY) * 16) and
//   (b) fills the tile UVs on request (FieldSet(dst, opt) -> fld::FieldData::setMeshInfo), 25 columns (baseX-4 .. baseX+20) x 38 rows (baseY-5 .. baseY+32), 8 floats (32 bytes) per quad,
//       row stride 25 * 32 = 800 bytes.
// (In DQ5 the same four immediates lived in drawBlock and FieldSet; here drawBlock only has the origin.)  Four ARM immediates make the block kFieldCols wide
// (59: back 18, forward 40, zoom 1.25 + panel shift fit) around the same tile:
//   0x14ad8c  drawBlock      sub r3, r3, #4          -> #kFieldBack          origin x of the mesh (tile units)
//   0x14a3c0  setMeshInfo    sub r1, r11, #4         -> #kFieldBack          first column
//   0x14a588  setMeshInfo    cmp r3, #0x14           -> #kFieldFwd           last column (loop while col + 1 - base <= 20)
//   0x14a5ac  setMeshInfo    addle r10, r10, #0x320  -> #(32 * kFieldCols)   row stride in bytes (800 = 25 quads * 32)
// Every word is checked before any is written; a different libdq6core build is left alone.  The host mesh (Field::Init) must use the same width.
#include "native/field_patch.hpp"

#include <kubridge.h>
#include <cstdint>
#include "loader/loader.h"
#include "utils/logger.h"

namespace NativeCall {

static const uint32_t kFieldSetGhidra = 0x14a5e0;        // Ghidra address of FieldSet (export); module base = FieldSet - (this - 0x10000)
struct Site { uint32_t ghidra, expect; uint32_t imm; };

// ARM data-processing immediate (8 bit value rotated right by an even amount); returns the 12 bit field or -1
static int ArmImm(uint32_t v) {
  for (int rot = 0; rot < 32; rot += 2) {
    uint32_t r = rot ? ((v << rot) | (v >> (32 - rot))) : v;     // rotate left by rot undoes "ror rot"
    if (r <= 0xFF) return (int)(((rot / 2) << 8) | r);
  }
  return -1;
}

bool PatchFieldBlock() {
  uintptr_t fs = loader_symbol("dq6core", "FieldSet");
  if (!fs) { l_error("PatchFieldBlock: FieldSet not found"); return false; }
  uintptr_t base = fs - (kFieldSetGhidra - 0x10000);
  const Site sites[] = {
    { 0x14ad8c, 0xe2433004u, (uint32_t)kFieldBack },
    { 0x14a3c0, 0xe24b1004u, (uint32_t)kFieldBack },
    { 0x14a588, 0xe3530014u, (uint32_t)kFieldFwd },
    { 0x14a5ac, 0xd28aae32u, (uint32_t)(32 * kFieldCols) },
  };
  uint32_t repl[4];
  for (int i = 0; i < 4; i++) {
    int imm = ArmImm(sites[i].imm);
    if (imm < 0) { l_error("PatchFieldBlock: immediate %u not encodable", sites[i].imm); return false; }
    repl[i] = (sites[i].expect & 0xFFFFF000u) | (uint32_t)imm;
    uint32_t cur = *(volatile uint32_t*)(base + sites[i].ghidra - 0x10000);
    if (cur != sites[i].expect) { l_error("PatchFieldBlock: unexpected word %08x at Ghidra %x (expected %08x), not patching", cur, sites[i].ghidra, sites[i].expect); return false; }
  }
  for (int i = 0; i < 4; i++) {
    void* a = (void*)(base + sites[i].ghidra - 0x10000);
    kuKernelCpuUnrestrictedMemcpy(a, &repl[i], sizeof(uint32_t));
    kuKernelFlushCaches(a, 4);
  }
  l_success("world map tile block widened to %d columns (back %d, forward %d)", kFieldCols, kFieldBack, kFieldFwd);
  return true;
}

}  // namespace NativeCall
