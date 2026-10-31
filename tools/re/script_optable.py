#!/usr/bin/env python3
"""Regenerate tools/re/script_ops.json (opcode -> command name) for libdq6core's script VM.

script::CommandFunction(void* cmd) is one big switch on the u16 opcode.  Cases that call cmdXxx() / cmnXxx() are named directly;
cases that call args::ScriptCommand::exec(g_CmdXxx) (multi-frame commands) load the command object through a PC-relative GOT slot,
which this script resolves with the .so's relocations / dynamic symbols.

  tools/re/decomp.sh dq6core work/scr/cf.c '~script::CommandFunction'
  python3 tools/re/script_optable.py work/re/bin/libdq6core.so work/scr/cf.c tools/re/script_ops.json
"""
import json, re, struct, subprocess, sys

so_path, src_path, out_path = sys.argv[1:4]
so = open(so_path, 'rb').read()
shoff, = struct.unpack_from('<I', so, 0x20)
shentsize, shnum = struct.unpack_from('<HH', so, 0x2e)
secs = [struct.unpack_from('<IIIIIIIIII', so, shoff + i * shentsize) for i in range(shnum)]
dynsym = [s for s in secs if s[1] == 11][0]
dynstr = secs[dynsym[6]]
cstr = lambda off: so[off:so.index(b'\0', off)].decode()
syms = []
for i in range(dynsym[5] // 16):
    n, v, sz, info, oth, shn = struct.unpack_from('<IIIBBH', so, dynsym[4] + i * 16)
    syms.append((cstr(dynstr[4] + n), v))
relocs = {}
for s in secs:
    if s[1] == 9:
        for i in range(s[5] // 8):
            off, info = struct.unpack_from('<II', so, s[4] + i * 8)
            relocs[off] = (info & 0xff, info >> 8)
phoff, = struct.unpack_from('<I', so, 0x1c)
phentsize, phnum = struct.unpack_from('<HH', so, 0x2a)
ph = [(o, va, fsz) for (t, o, va, pa, fsz, msz, fl, al) in
      (struct.unpack_from('<IIIIIIII', so, phoff + i * phentsize) for i in range(phnum)) if t == 1]
def vw(va):
    for off, v, fsz in ph:
        if v <= va < v + fsz:
            return struct.unpack_from('<I', so, off + va - v)[0]
W = lambda ghidra: vw(ghidra - 0x10000)            # Ghidra address = .so vaddr + 0x10000
byaddr = {}
for n, v in syms:
    if v:
        byaddr.setdefault(v, []).append(n)
dem = lambda n: subprocess.run(['c++filt', n], capture_output=True, text=True).stdout.strip()

src = open(src_path).read()
m = re.search(r'iVar2 = (DAT_[0-9a-f]+) \+ 0x([0-9a-f]+);', src)
base = (W(int(m.group(1)[4:], 16)) + int(m.group(2), 16)) & 0xffffffff
cases = re.split(r'\n  case (0x[0-9a-f]+|\d+):\n', src.split('switch(*(undefined2 *)param_1) {')[1])
tab = {}
for i in range(1, len(cases), 2):
    op, body = int(cases[i], 0), cases[i + 1]
    mm = re.search(r'ScriptCommand::exec\(\*\(CommandParameter \*\*\)\(iVar2 \+ (DAT_[0-9a-f]+)\)\)', body)
    if mm:
        slot = ((base + W(int(mm.group(1)[4:], 16))) & 0xffffffff) - 0x10000
        r = relocs.get(slot)
        if r and r[1]:
            name = dem(syms[r[1]][0])
        else:
            names = byaddr.get(vw(slot))
            name = dem(names[0]) if names else 'unresolved_%x' % slot
        tab[op] = name.replace('script::g_', '')
    else:
        f = re.findall(r'(c(?:md|mn)\w+)\(', body)
        tab[op] = f[0] if f else 'nop%d' % op
json.dump(tab, open(out_path, 'w'), indent=0, sort_keys=True)
print(len(tab), 'opcodes')
