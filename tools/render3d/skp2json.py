import struct, sys, json, re, glob, os
X, out = sys.argv[1], sys.argv[2]; d = open(X + '/model.dat', 'rb').read()
def kids(a, b):
    r = []
    while a + 6 <= b:
        t, n = struct.unpack_from('<HI', d, a); r.append((t, a+6, a+6+n)); a += 6 + n
    return r
def sub(n, *path):
    for t in path:
        n = next((k for k in kids(n[1], n[2]) if k[0] == t), None)
        if n is None: return None
    return n
def all_(n, t): return [k for k in kids(n[1], n[2]) if k[0] == t] if n else []
def num(n): return int.from_bytes(d[n[1]:n[2]], 'little') if n else None
def dbl(n): return struct.unpack('<%dd' % ((n[2]-n[1])//8), d[n[1]:n[2]])
def ident(n): return num(sub(n, 1500, 1502))
root = kids(0, len(d))[0]
mats = {}
for m in all_(sub(root, 503, 12500, 12501), 13000):
    c = sub(m, 13004); mats[ident(m)] = d[c[1]:c[2]].decode('utf8', 'replace') if c else '?'
def ents(e):
    V, E, F, I = {}, {}, [], []
    for v in all_(sub(e, 5001), 2500): V[ident(v)] = dbl(sub(v, 2501))
    for x in all_(sub(e, 5002), 3000): E[ident(sub(x, 2000))] = (num(sub(x, 3001)), num(sub(x, 3002)))
    for f in all_(sub(e, 5003), 3500):
        loops = []
        for l in all_(sub(f, 3502), 4500):
            p = []
            for u in all_(sub(l, 4501), 4000):
                a, b = E[num(sub(u, 4001))]; p.append(a if num(sub(u, 4002)) else b)
            loops.append(p)
        F.append((loops, num(sub(f, 2000, 2001)), num(sub(f, 3503)), dbl(sub(f, 3501))))
    for tag, w in ((5004, 6500), (5005, 7500), (5008, 8000)):
        for i in all_(sub(e, tag), w):
            i = i if w == 6500 else sub(i, 6500); I.append((num(sub(i, 6503)), dbl(sub(i, 6502)), num(sub(i, 2000, 2001))))
    return dict(V={str(k): v for k, v in V.items()}, F=F, I=I)
defs = {}
for x in all_(sub(root, 505, 6000, 6001), 5500):
    n = sub(x, 5502); r = ents(sub(x, 5000)); r['name'] = d[n[1]:n[2]].decode('utf8', 'replace'); defs[ident(sub(x, 5000, 2000))] = r
r0 = ents(sub(root, 502, 5000))
xml = {}
for f in glob.glob(X + '/materials/*/material.xml'):
    t = open(f, encoding='utf8', errors='replace').read(); xml[os.path.basename(os.path.dirname(f))] = re.sub(r'<n0:thumb.*|[A-Za-z0-9+/=]{200,}', '', t)[:900]
json.dump(dict(root=r0, defs=defs, mats=mats, xml=xml), open(out, 'w'))
print('root: v%d f%d i%d' % (len(r0['V']), len(r0['F']), len(r0['I'])), [i[0] for i in r0['I']]); print('materialy', mats)
for k, v in defs.items():
    if v['I'] or len(v['F']) > 250: print(k, v['name'][:30], 'v%d f%d' % (len(v['V']), len(v['F'])), 'inst', [i[0] for i in v['I']][:14])
print(list(xml.items())[0])
