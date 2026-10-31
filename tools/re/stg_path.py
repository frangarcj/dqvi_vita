#!/usr/bin/env python3
"""Plan a walking route inside a map stage from its collision walls (scene coordinates) and print `goto` waypoints for the input script.

  python3 tools/re/stg_path.py <assets/map/NAME.stg> <x0> <z0> <x1> <z1> [--radius 0.45] [--step 0.25]

Walls = non-floor polygons of the `.stg` (see stg_exits.py) whose height range overlaps 0.2..1.2 and that carry no exit surface; each is reduced to its footprint
segment (the longest pair of vertices), inflated by the hero radius, and A* runs on a grid.  NPCs and the characters' own collision are not modelled.
Only a planning aid: the closed-loop `goto` still has to confirm each waypoint.
"""
import heapq, math, sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from stg_exits import polys

def walls_of(path):
    segs = []
    for p, v, attr, obj, surf in polys(path):
        ax, ay, az = [v[1][i] - v[0][i] for i in range(3)]; bx, by, bz = [v[2][i] - v[0][i] for i in range(3)]
        nx, ny, nz = ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx
        l = math.sqrt(nx * nx + ny * ny + nz * nz) or 1
        if abs(ny) / l > 0.5:
            continue
        if surf not in (0xffffffff, 0xffff):
            continue
        ys = [q[1] for q in v]
        if max(ys) < 0.2 or min(ys) > 1.2:
            continue
        pts = [(q[0], -q[2]) for q in v]
        a, b = max(((a, b) for a in pts for b in pts), key=lambda t: (t[0][0] - t[1][0]) ** 2 + (t[0][1] - t[1][1]) ** 2)
        segs.append((a, b))
    return segs

def dist_seg(px, pz, a, b):
    dx, dz = b[0] - a[0], b[1] - a[1]
    l2 = dx * dx + dz * dz
    t = 0 if l2 == 0 else max(0, min(1, ((px - a[0]) * dx + (pz - a[1]) * dz) / l2))
    return math.hypot(px - (a[0] + t * dx), pz - (a[1] + t * dz))

def plan(path, s, g, radius=0.45, step=0.25):
    segs = walls_of(path)
    xs = [p[0] for sg in segs for p in sg] + [s[0], g[0]]; zs = [p[1] for sg in segs for p in sg] + [s[1], g[1]]
    x0, x1, z0, z1 = min(xs) - 2, max(xs) + 2, min(zs) - 2, max(zs) + 2
    W, H = int((x1 - x0) / step) + 1, int((z1 - z0) / step) + 1
    buckets = {}
    for a, b in segs:
        for i in range(int((min(a[0], b[0]) - radius - x0) / step) - 1, int((max(a[0], b[0]) + radius - x0) / step) + 2):
            for j in range(int((min(a[1], b[1]) - radius - z0) / step) - 1, int((max(a[1], b[1]) + radius - z0) / step) + 2):
                buckets.setdefault((i, j), []).append((a, b))
    def free(i, j):
        px, pz = x0 + i * step, z0 + j * step
        return all(dist_seg(px, pz, a, b) > radius for a, b in buckets.get((i, j), []))
    si, sj = round((s[0] - x0) / step), round((s[1] - z0) / step)
    gi, gj = round((g[0] - x0) / step), round((g[1] - z0) / step)
    openq = [(0, si, sj)]; came = {(si, sj): None}; cost = {(si, sj): 0}
    while openq:
        _, i, j = heapq.heappop(openq)
        if (i, j) == (gi, gj):
            break
        for di in (-1, 0, 1):
            for dj in (-1, 0, 1):
                if not di and not dj:
                    continue
                n = (i + di, j + dj)
                if not (0 <= n[0] < W and 0 <= n[1] < H) or not free(*n):
                    continue
                c = cost[(i, j)] + (1.414 if di and dj else 1)
                if n not in cost or c < cost[n]:
                    cost[n] = c; came[n] = (i, j)
                    heapq.heappush(openq, (c + math.hypot(gi - n[0], gj - n[1]), n[0], n[1]))
    if (gi, gj) not in came:
        return None
    pts = []; n = (gi, gj)
    while n:
        pts.append((x0 + n[0] * step, z0 + n[1] * step)); n = came[n]
    pts.reverse()
    # greedy line-of-sight smoothing
    def clear(a, b):
        d = math.hypot(b[0] - a[0], b[1] - a[1]); k = max(1, int(d / (step / 2)))
        for t in range(k + 1):
            px, pz = a[0] + (b[0] - a[0]) * t / k, a[1] + (b[1] - a[1]) * t / k
            i, j = round((px - x0) / step), round((pz - z0) / step)
            if not free(i, j) or not free(int((px - x0) / step), int((pz - z0) / step)):
                return False
        return True
    out = [pts[0]]; i = 0
    while i < len(pts) - 1:
        k = len(pts) - 1
        while k > i + 1 and not clear(pts[i], pts[k]):
            k -= 1
        out.append(pts[k]); i = k
    return out

if __name__ == '__main__':
    a = sys.argv[1:]
    r = 0.45; st = 0.25
    if '--radius' in a:
        i = a.index('--radius'); r = float(a[i + 1]); del a[i:i + 2]
    if '--step' in a:
        i = a.index('--step'); st = float(a[i + 1]); del a[i:i + 2]
    res = plan(a[0], (float(a[1]), float(a[2])), (float(a[3]), float(a[4])), r, st)
    if not res:
        print('no route'); sys.exit(1)
    for x, z in res[1:]:
        print('goto %.1f %.1f 0.5 400 0' % (x, z))
