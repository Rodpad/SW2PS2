#!/usr/bin/env python3
"""window.py console.log [from_s=7] [to_s=16]: per run, emulator/game fps for seconds from..to after the state loads
(the per-second 'tN' stats lines; t1 is the first second after loading)."""
import re, sys
log = sys.argv[1]; a = int(sys.argv[2]) if len(sys.argv) > 2 else 7; b = int(sys.argv[3]) if len(sys.argv) > 3 else 16
run, loaded, rows = None, False, {}
for l in open(log, errors='replace'):
    m = re.match(r"autotest: run (\d+): game '([^']*)'", l)
    if m: run = int(m.group(1)); loaded = False; rows[run] = (m.group(2), l, []); continue
    if l.startswith('state: slot') and 'loaded' in l: loaded = True; continue
    m = re.match(r't(\d+) Game (\d+) fps\s+Emu ([\d.]+) fps', l)
    if m and run is not None and loaded and a <= int(m.group(1)) <= b:
        rows[run][2].append((float(m.group(3)), int(m.group(2))))
late = {}
run = None
for l in open(log, errors='replace'):
    m = re.match(r"autotest: run (\d+): game", l)
    if m: run = int(m.group(1)); continue
    m = re.search(r'game frames (\d+) .*late >17.5 ms (\d+) \(([\d.]+)%\).*longest late run (\d+).*time lost (\d+) ms', l)
    if m and run is not None: late[run] = '| late %5s%% run %s lost %4s ms' % (m.group(3), m.group(4), m.group(5))
base_keys = None
for r, (g, line, v) in rows.items():
    try:
        import json as _j
        cfg = _j.loads(line[line.index('{'):line.rindex('}') + 1]); cfg.pop('press', None)
    except Exception: cfg = {}
    if base_keys is None: base_keys = dict(cfg)
    diff = ' '.join(f'{k}={cfg[k]}' for k in cfg if base_keys.get(k, None) != cfg[k] and k not in ('game',)) or '-'

    res = re.search(r'"resolution":(\d)', line); res = res.group(1) if res else '?'
    if not v: print(f'run {r}: no samples'); continue
    emu = [x[0] for x in v]; game = [x[1] for x in v]
    print(f'run {r} [{diff}] res{res}: emu avg {sum(emu)/len(emu):.1f} min {min(emu):.1f} | game avg {sum(game)/len(game):.1f} min {min(game)} | {len(v)} s | ' + ' '.join(f'{x:.0f}' for x in emu) + ' ' + late.get(r, ''))
