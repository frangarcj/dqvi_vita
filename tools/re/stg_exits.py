#!/usr/bin/env python3
"""List the exit / trigger polygons of a map stage and where they lead.

  python3 tools/re/stg_exits.py <assets/map/NAME.stg> [--links <assets/map/map_link.bin> --floors <assets/leveldata/dq6ds_floor_list.dat>]

`.stg` = native stage: `0x78563412` header, map object table (uid / object index pairs), then a `LOCN` chunk whose collision polygons are
0x60 bytes each (4 vertices x 3 Fix32, normal x 3, attribute word, object id u16, surface u32 at +0x44; the polygon block starts 0x4f4 bytes after the
`LOCN` tag in every stage looked at).  Polygon z is the script's z (scene z = -z).  A polygon's `surface` word is an exit id: `0x1xxxx` = go to the map listed
for it in map_link.bin (stairs, doors, openings), `0x7xxxx` = world map, `0x5xxxx` = event trigger zone, `0x3xxxx` = hazard floor, `0xffffffff` = nothing.
"""
import struct, sys

def S(x):
    return x - (1 << 32) if x >= 1 << 31 else x

def polys(path):
    d = open(path, 'rb').read()
    base = d.find(b'LOCN') + 4
    total = struct.unpack_from('<24H', d, base)[6]
    o = base + 0x4f4 - 1180
    out = []
    for p in range(total):
        w = struct.unpack_from('<24I', d, o + p * 0x60)
        v = [(S(w[3 * k]) / 4096, S(w[3 * k + 1]) / 4096, S(w[3 * k + 2]) / 4096) for k in range(4)]
        out.append((p, v, w[15], w[16] & 0xffff, w[17]))
    return out

def load_links(path, floors):
    d = open(path, 'rb').read()
    data = d[8:8 + 23076]
    ix = d[23084 + 8:23084 + 8 + 3904]
    cnt = struct.unpack_from('<H', ix, 0)[0]
    names = {}
    if floors:
        f = open(floors, 'rb').read()
        for o in range(0x20, len(f) - 15, 16):
            fid, kind = struct.unpack_from('<HH', f, o + 4)
            nm = f[o + 8:o + 16].split(b'\0')[0].decode('latin1')
            if nm:
                names[fid] = nm
    links = {}
    for mid, n, off in (struct.unpack_from('<HHH', ix, 2 + 6 * i) for i in range(cnt)):
        for i in range(n):
            a, b, c = struct.unpack_from('<III', data, off + 12 * i)
            links[(names.get(mid, mid), a)] = names.get(c & 0xffff, c & 0xffff)
    return links, names

if __name__ == '__main__':
    a = sys.argv[1:]
    links, me = {}, None
    if '--links' in a:
        i = a.index('--links'); lp = a[i + 1]; del a[i:i + 2]
        fl = None
        if '--floors' in a:
            i = a.index('--floors'); fl = a[i + 1]; del a[i:i + 2]
        links, _ = load_links(lp, fl)
    me = a[0].split('/')[-1].replace('.stg', '')
    seen = {}
    for p, v, attr, obj, surf in polys(a[0]):
        if surf == 0xffffffff or surf == 0xffff:
            continue
        xs = [q[0] for q in v]; ys = [q[1] for q in v]; zs = [q[2] for q in v]
        k = seen.setdefault(surf, [1e9, -1e9, 1e9, -1e9, 1e9, -1e9, 0])
        k[0] = min(k[0], min(xs)); k[1] = max(k[1], max(xs)); k[2] = min(k[2], min(zs)); k[3] = max(k[3], max(zs)); k[4] = min(k[4], min(ys)); k[5] = max(k[5], max(ys)); k[6] += 1
    for surf, k in sorted(seen.items()):
        dest = links.get((me, surf), '')
        print('surface %#08x (type %d, id %d) %2d polygons: x %.1f..%.1f  scene z %.1f..%.1f  y %.1f..%.1f  -> %s' % (surf, surf >> 16, surf & 0xffff, k[6], k[0], k[1], -k[3], -k[2], k[4], k[5], dest))
