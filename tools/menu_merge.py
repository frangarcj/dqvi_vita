#!/usr/bin/env python3
"""tools/menu_merge.py -- DQ5 -> DQ6 delta for MenuPortItemTable*.cpp functions by 3-way merge.
base = menu_cs2cpp output of the DQ5 C# method, theirs = the same for the DQ6 C# method, ours = the current C++ (DQ5 port incl. its adaptations).
`git merge-file` carries the DQ6 delta into the ported function and keeps the hand adaptations (arrays, Layout, lambdas). Conflicts stay in the file as markers.
Usage: tools/menu_merge.py [--dq5 FILE.cs] [--dq6 FILE.cs] Make_X Sub_Y ...   (or --all-changed)"""
import re, sys, os, glob, subprocess, tempfile, importlib.util
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
spec = importlib.util.spec_from_file_location('cs2cpp', HERE + '/menu_cs2cpp.py'); cs = importlib.util.module_from_spec(spec); spec.loader.exec_module(cs)
DQ5 = '/Users/frangar/Fun/dqv/re/cs_out/Assembly-CSharp/MenuPortItemTable.cs'
DQ6 = ROOT + '/work/re/cs_out/Assembly-CSharp/MenuPortItemTable.cs'
if not os.path.exists(DQ6): DQ6 = '/Users/frangar/Fun/dqvi/work/re/cs_out/Assembly-CSharp/MenuPortItemTable.cs'
m5 = cs.methods(open(DQ5).read()); m6 = cs.methods(open(DQ6).read())
files = {f: open(f).read().split('\n') for f in glob.glob(ROOT + '/source/game/MenuPortItemTable*.cpp')}
def cppfind(name):
    for f, ls in files.items():
        for i, l in enumerate(ls):
            if re.match(r'[\w:\*<> ]+?\s+MenuPortItemTable::' + re.escape(name) + r'\(', l):
                j = i
                while ls[j] != '}': j += 1
                return f, i, j
def merge(name):
    if name not in m5 or name not in m6: return 'skip (not in both)'
    if len(m5[name]) > 1 or len(m6[name]) > 1: return 'skip (overloads)'
    if m5[name] == m6[name]: return 'same'
    loc = cppfind(name)
    if not loc: return 'no C++ function'
    f, i, j = loc
    base = cs.conv_method(name, m5[name][0]); theirs = cs.conv_method(name, m6[name][0]); ours = '\n'.join(files[f][i:j+1])
    with tempfile.TemporaryDirectory() as d:
        for n, t in (('ours', ours), ('base', base), ('theirs', theirs)): open(d + '/' + n, 'w').write(t + '\n')
        r = subprocess.run(['git', 'merge-file', '-p', '-L', 'ported', '-L', 'dq5', '-L', 'dq6', d + '/ours', d + '/base', d + '/theirs'], capture_output=True, text=True)
    out = r.stdout.rstrip('\n').split('\n')
    files[f][i:j+1] = out
    # indices shift: refresh the cache
    return 'CONFLICTS %d' % r.returncode if r.returncode > 0 else 'merged'
if __name__ == '__main__':
    names = [a for a in sys.argv[1:] if not a.startswith('--')]
    if '--all-changed' in sys.argv: names = [n for n in m6 if n in m5 and m5[n] != m6[n]]
    for n in sorted(names): print(n, merge(n))
    for f, ls in files.items(): open(f, 'w').write('\n'.join(ls))
