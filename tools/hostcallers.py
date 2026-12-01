#!/usr/bin/env python3
"""hostcallers.py log.txt sw2ps2.elf [function substring ...]: callers (lr) of sampled functions from 'host caller pairs'."""
import re, sys, subprocess, bisect, collections
log, elf = sys.argv[1], sys.argv[2]; want = sys.argv[3:]
line = [l for l in open(log, errors='replace') if l.startswith('host caller pairs')][-1]
pairs = [(int(a, 16), int(b, 16), int(c)) for a, b, c in re.findall(r' ([0-9a-f]+)/([0-9a-f]+):(\d+)', line)]
nm = subprocess.run(['/opt/devkitpro/devkitA64/bin/aarch64-none-elf-nm', '-C', '--defined-only', elf], capture_output=True, text=True).stdout
syms = []
for l in nm.split('\n'):
    p = l.split(' ', 2)
    if len(p) == 3 and p[1].lower() in ('t', 'w'): syms.append((int(p[0], 16), p[2]))
syms.sort(); addrs = [s[0] for s in syms]
base = [a for a, n in syms if n.startswith('profMain')][0] - 0x10000000
def name(o):
    if o == 0xffffffff: return '(outside image)'
    k = bisect.bisect_right(addrs, o + base) - 1
    return syms[k][1][:90] if k >= 0 else '?'
by = collections.defaultdict(collections.Counter)
for pc, lr, c in pairs: by[name(pc)][name(lr)] += c
tot = sum(c for _, _, c in pairs)
for fn, cs in sorted(by.items(), key=lambda x: -sum(x[1].values())):
    if want and not any(w in fn for w in want): continue
    n = sum(cs.values())
    if not want and n * 1000 < tot: continue
    print('%5.1f%% %s' % (n * 100 / tot, fn))
    for caller, c in cs.most_common(6): print('        %5.1f%% <- %s' % (c * 100 / tot, caller))
