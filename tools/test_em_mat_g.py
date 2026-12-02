#!/usr/bin/env python3
"""G subspecies materials on the PC G build (build/mhg/pc/mhview_g), hidden and muted: enemy_trans' per-clay /
per-material state (rt_em_materials, src/pc/rt/rt_em.c: G's em_material_sub sends kinds 35-50 to their base kind's
case, kind 36 has its own case) read from the hidden-material masks the PC draws with (RT_EM_MAT_TRACE), plus a tail
cut (RT_EM_POKE part 8 broken + a hit) and one picture per run (build/show/emmat_g/<tag>.png).

  kind 37 (quest 10038, base 1 Rathian), 49 (10033, base 11 Rathalos), 44 (10042, base 26 Monoblos): the subspecies
  hides materials (before the round 6 / 7 port: nothing hidden, broken and whole parts drawn together), its broken-part
  pokes change the masks, and the tail cut leaves part 1 undrawn on the body.
  kind 36 (no offline quest: quest 10038's kind 37 swapped to 36 with RT_QEM_KIND): its own case, clay 1 hides
  materials by HAGI(5) and clay 4 by HAGI(0) / HAGI(5).
usage: tools/test_em_mat_g.py [tag ...]       (tags: k37 k37b k37t k49 k49b k49t k44 k44t k36 k36b)
Exit 0 when every check passes. Pictures are not compared; they are there to look at."""
import os, re, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import act_lib
from act_lib import run

act_lib.EXE = os.path.join(act_lib.ROOT, os.environ.get('BIN', 'build/mhg/pc/mhview_g'))
act_lib.DISC = os.path.join(act_lib.ROOT, 'disc/mhg')
act_lib.OUT = os.path.join(act_lib.ROOT, 'build/show/emmat_g')
os.makedirs(act_lib.OUT, exist_ok=True)

BASE = {'RT_EM_MAT_TRACE': 1, 'RT_QUEST_STAGE': 1, 'RT_PL_GOD': 1}
TAIL = lambda k: {'RT_EM_POKE': '%d:0x957:1@200;%d:0x38D:1@200' % (k, k)}
RUNS = {   # tag: (quest, kind, env, ticks)
    'k37': (10038, 37, {}, 150),
    'k37b': (10038, 37, {'RT_EM_POKE': '37:0x312:1;37:0x31A:1;37:0x33A:2'}, 150),     # HAGI 1, 2 broken, 6 twice (as q10b)
    'k37t': (10038, 37, TAIL(37), 400),
    'k49': (10033, 49, {}, 150),
    'k49b': (10033, 49, {'RT_EM_POKE': '49:0x312:1;49:0x31A:1;49:0x33A:2'}, 150),
    'k49t': (10033, 49, TAIL(49), 400),
    'k44': (10042, 44, {}, 150),
    'k44t': (10042, 44, TAIL(44), 400),
    'k36': (10038, 36, {'RT_QEM_KIND': '37:36'}, 150),
    'k36b': (10038, 36, {'RT_QEM_KIND': '37:36', 'RT_EM_POKE': '36:0x332:3;36:0x30A:1'}, 150),  # HAGI(5) 3, HAGI(0) 1
}

def masks(t, kind):
    """{part: [masks]} and the parts not drawn"""
    m, nd = {}, set()
    for x in re.finditer(r'em-mat: kind %d part (\d+) hides materials 0x([0-9a-f]+)' % kind, t):
        m.setdefault(int(x.group(1)), []).append(int(x.group(2), 16))
    for x in re.finditer(r'em-mat: kind %d part (\d+) not drawn' % kind, t):
        nd.add(int(x.group(1)))
    return m, nd

def one(tag):
    q, kind, env, ticks = RUNS[tag]
    e = dict(BASE)
    e.update(env)
    t = run(tag, 'idle*%d' % ticks, 0, quest=q, secs=ticks / 30.0 + 3, env=e, extra=('--mute',))
    return tag, t

def main():
    tags = sys.argv[1:] or list(RUNS)
    with ThreadPoolExecutor(2) as ex:
        logs = dict(ex.map(one, tags))
    bad, said = [], []
    for tag in tags:
        t = logs[tag]
        kind = RUNS[tag][1]
        tail = t.strip().split('\n')[-1] if t.strip() else ''
        if 'EXIT ' in tail or 'TIMEOUT' in t or 'Segmentation' in t:
            bad.append('%s crashed (%s)' % (tag, os.path.join(act_lib.OUT, tag + '.log')))
            continue
        m, nd = masks(t, kind)
        said.append('%s: %s%s' % (tag, ' '.join('p%d %s' % (p, '/'.join('%03x' % v for v in vs)) for p, vs in sorted(m.items()))
                                  or 'nothing hidden', (' not drawn %s' % sorted(nd)) if nd else ''))
        if not m and not nd:
            bad.append('%s: kind %d hides no material (MH1 rules: all drawn)' % (tag, kind))
        if tag.endswith('t'):
            if 'em-tail: kind %d tail cut' % kind not in t or 1 not in nd:
                bad.append('%s: no tail cut / part 1 still drawn' % tag)
    for a, b in (('k37', 'k37b'), ('k49', 'k49b'), ('k36', 'k36b')):
        if a in logs and b in logs:
            ka = RUNS[a][1]
            if masks(logs[a], ka)[0] == masks(logs[b], ka)[0]:
                bad.append('%s / %s: the broken-part pokes changed no mask' % (a, b))
    print('\n'.join(said))
    print('PASS' if not bad else 'FAIL: ' + '; '.join(bad))
    return 0 if not bad else 1

if __name__ == '__main__':
    sys.exit(main())
