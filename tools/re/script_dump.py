#!/usr/bin/env python3
"""Disassemble Dragon Quest VI map scripts (assets/script/<map>.bin from the OBB).

Container ("ar::Pack"): name[16] u32 count u32 hdr u32 tablesize u32 pad, then count x (offset,size);
item i = base + hdr + offset.  Nesting (decoded from args::ScriptEngine/ScriptGroup/ScriptObject/ScriptParam::setup):
  script            = N script groups                       (args::ScriptEngine::setup(buf, group) picks one)
  scriptgroup       = [0] main object, [1..] map script objects
  scriptobject      = [0] placement (0x30 bytes, args::PlacementParameter)
                      [1] "initialize" [2] "execute" [3] "terminate"   (three args::ScriptParam)
  ScriptParam       = [0] depth byte per command  [1] u32 offset per command  [2] command blob
  command           = u16 opcode, u8 flags, u8 ?, args... (script::CommandFunction switches on the opcode)
flags (script::checkCommandType, ScriptParam::get/checkScriptCommandStatus): bit0 = run once (bit6 marks it done),
bit1 = clear flag (sibling sequence is reset when its last command finishes).
Execution (args::ScriptTree::recursiveTree): every frame the tree is walked from the top; a command that returns true
runs its children (greater depth); a command that has not finished (status bit6 clear for flagged commands) stops the walk.

Usage: script_dump.py [--floors dq6ds_floor_list.dat] [--group N] <script.bin>...   (OBB: assets/script/*.bin, assets/leveldata/dq6ds_floor_list.dat)
"""
import json, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
OPS = {int(k): v for k, v in json.load(open(os.path.join(HERE, 'script_ops.json'))).items()}

FLOORS = {}      # floor id -> map name (assets/leveldata/dq6ds_floor_list.dat, 16-byte records from 0x20: u32, u16 id, u16 kind, char name[8])
KIND = {0: 'GLOBAL', 1: 'AREA', 2: 'LOCAL'}      # script::cmdGetFlag / ScriptTypesUtility::setScriptFlag: status::g_GlobalFlag / g_AreaFlag / g_LocalFlag


def fx(v):          # Fix32 (20.12): metres
    return v / 4096.0


def wpos(x, y, z):  # the script's z axis is the opposite of the world / scene-log z (Barbara placement z=+4.97 -> scene z=-5.0)
    return 'world(%.2f, %.2f, %.2f)' % (fx(x), fx(y), -fx(z))


def decode_args(op, name, w, raw):
    n = len(w)
    try:
        if name in ('cmdGetFlag', 'cmdSetFlag') and n >= 3:
            return '%s[%d] %s %d' % (KIND.get(w[0], w[0]), w[1], '==' if name == 'cmdGetFlag' else '=', 0 if w[2] == 0 else 1)
        if name in ('cmdSetPlayerPosition', 'cmdSetCharacterPosition') and n >= 3:
            return wpos(*w[:3])
        if name in ('CmdCharacterMove2To', 'CmdPlayerMove2To') and n >= 5:
            return '%s speed=%d %s' % (wpos(*w[:3]), w[3], 'relative' if w[4] == 1 else 'absolute')
        if name == 'cmdFloorChange' and n >= 5:
            return 'floor %d (%s) %s dir=%d flag=%d' % (w[0], FLOORS.get(w[0], '?'), wpos(*w[1:4]), w[4], w[5] if n > 5 else 0)
        if name in ('CmdSpeakToPlayer1', 'CmdSpeakToPlayer2', 'CmdSpeakToPlayer1WaitClosing', 'CmdSpeakToPlayer2WaitClosing', 'CmdSpeakToPlayerSelfClosing',
                    'CmdMessage1', 'CmdMessage2', 'CmdMessage1WaitClosing', 'CmdMessage2WaitClosing') and n >= 2:
            return 'msg %d x%d' % (w[0], w[1])
        if name == 'cmnSetEventDoor' and n >= 2:
            return 'door uid %d type %d%s' % (w[0], w[1], ' (LOCKED: never opens, shows a message)' if w[1] == 4 else '')
        if name == 'cmdSearchMapObj2' and n >= 1:
            return 'map object uid %d (A pressed facing it)' % w[0]
        if name == 'cmdSetup' and n >= 1:
            return 'enable script object %d' % (w[0] + 1)
        if name == 'cmdEncountSetFlag' and n >= 4:
            return '%s encounter %d result-flags %d,%d' % ('event' if w[0] == 1 else 'random', w[1], w[2], w[3])
        if name == 'cmdIsTrigger2' and n >= 8:
            return 'player inside %s..%s dir=%d inside=%d' % (wpos(*w[0:3]), wpos(*w[3:6]), w[6], w[7])
        if name in ('cmdSetMapLinkOnOff',) and n >= 2:
            return 'link %#x %s' % (w[0], 'on' if w[1] == 0 else 'off')
        if name == 'CmdFadein' and n >= 3:
            return 'mode %d colour %d frames %d' % tuple(w[:3])
    except Exception:
        pass
    return None


def pack(d, base=0):
    name = d[base:base + 16].split(b'\0')[0].decode('latin1')
    cnt, hdr, tsz, _ = struct.unpack_from('<IIII', d, base + 16)
    ents = [struct.unpack_from('<II', d, base + 32 + 8 * i) for i in range(cnt)]
    return name, [(base + hdr + o, s) for o, s in ents]


def parse_param(d, base):
    n, items = pack(d, base)
    depth = d[items[0][0]:items[0][0] + items[0][1]]
    offs = struct.unpack_from('<%dI' % (items[1][1] // 4), d, items[1][0])
    blob_base, blob_size = items[2]
    cmds = []
    for i, o in enumerate(offs[:len(depth)]):
        end = offs[i + 1] if i + 1 < len(offs) else blob_size
        raw = d[blob_base + o:blob_base + end]
        cmds.append((i, depth[i], raw))
    return cmds


def fmt_cmd(i, depth, raw):
    if len(raw) < 4:
        return '%s#%d (short %r)' % ('  ' * depth, i, raw)
    op, fl, b3 = struct.unpack_from('<HBB', raw, 0)
    words = struct.unpack_from('<%di' % ((len(raw) - 4) // 4), raw, 4)
    name = OPS.get(op, 'op%#x' % op)
    dec = decode_args(op, name, words, raw)
    flags = ''
    if fl:
        flags = ' [%s%s%s]' % ('once ' if fl & 1 else '', 'clr ' if fl & 2 else '', 'f=%#x' % fl)
    a = dec if dec else ' '.join(str(w) if abs(w) < 100000 else '%#x' % (w & 0xffffffff) for w in words)
    return '%s#%d %s(%#x)%s b3=%d  %s' % ('  ' * depth, i, name, op, flags, b3, a)


def load_floors(path):
    try:
        f = open(path, 'rb').read()
        for o in range(0x20, len(f) - 15, 16):
            fid, kind = struct.unpack_from('<HH', f, o + 4)
            nm = f[o + 8:o + 16].split(b'\0')[0].decode('latin1')
            if nm:
                FLOORS[fid] = nm
    except OSError:
        pass


def dump(path, group=None, showops=False):
    d = open(path, 'rb').read()
    n, groups = pack(d)
    print('%s: %s, %d script groups' % (os.path.basename(path), n, len(groups)))
    for gi, (gb, gs) in enumerate(groups):
        if group is not None and gi != group:
            continue
        gn, objs = pack(d, gb)
        total = 0
        out = []
        for oi, (ob, os_) in enumerate(objs):
            on, parts = pack(d, ob)
            pl = d[parts[0][0]:parts[0][0] + parts[0][1]]
            pw = struct.unpack_from('<%di' % (len(pl) // 4), pl)
            pf = struct.unpack_from('<%df' % (len(pl) // 4), pl)
            sect = []
            for pi, pname in ((1, 'initialize'), (2, 'execute'), (3, 'terminate')):
                cmds = parse_param(d, parts[pi][0])
                if cmds:
                    sect.append((pname, cmds))
                    total += len(cmds)
            if not sect and not any(pw):
                continue
            if oi == 0:
                out.append('  object 0 (MAIN: map script, no character)')
            else:   # placement words (args::PlacementParameter, 0x30 bytes): [1] chara data id (dq6ds_chara_data; 999 = invisible trigger), [2] kind, [3..5] x y z (Fix32)
                out.append('  object %d: chara id %d kind %d at %s   raw placement %s' % (oi, pw[1], pw[2], wpos(pw[3], pw[4], pw[5]), list(pw[:6])))
            for pname, cmds in sect:
                out.append('    -- %s (%d cmds)' % (pname, len(cmds)))
                for c in cmds:
                    out.append('    ' + fmt_cmd(*c))
        if total or group is not None:
            print('\n== group %d: %d objects, %d commands ==' % (gi, len(objs), total))
            print('\n'.join(out))


if __name__ == '__main__':
    args = sys.argv[1:]
    g = None
    if '--floors' in args:
        i = args.index('--floors'); load_floors(args[i + 1]); del args[i:i + 2]
    if '--group' in args:
        i = args.index('--group'); g = int(args[i + 1]); del args[i:i + 2]
    for p in args:
        dump(p, g)
