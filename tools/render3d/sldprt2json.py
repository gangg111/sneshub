# tessellation out of a SolidWorks part's Contents/DisplayLists stream (triangle strips per face)
import struct, sys, json
import numpy as np
d = open(sys.argv[1], 'rb').read(); arr = []; i = 0
while True:
    i = d.find(b'\x64\0\0\0\x02\0\0\0', i)
    if i < 4: 
        if i < 0: break
        i += 1; continue
    size, n = struct.unpack_from('<i', d, i-4)[0], struct.unpack_from('<i', d, i+8)[0]
    if size in (4, 8, 12) and 0 < n < 1e6 and i+12+n*size <= len(d): arr.append((size, n, i+12)); i += 12 + n*size
    else: i += 1
from collections import Counter; print(Counter(a[0] for a in arr), arr[:8])
arr = [a for a in arr if a[0] == 12]; V, F, faces, bad = [], [], 0, []; k = 0
while k+1 < len(arr):
    (_, n, x), (_, m2, y) = arr[k], arr[k+1]
    if m2 != n or y != x + n*12 + 16: k += 1; continue
    o, L, tot = x-20, [], 0                 # strip lengths stand right before the array header, last one first
    while tot < n and len(L) < n:
        v = struct.unpack_from('<i', d, o)[0]
        if not 3 <= v <= n: break
        L.insert(0, v); tot += v; o -= 4
    if tot != n: bad.append((n, x, d[x-60:x-16].hex(' ', 4))); k += 2; continue
    p, q = [np.frombuffer(d, '<f4', n*3, z).reshape(-1, 3) for z in (x, y)]
    if abs(np.linalg.norm(p, axis=1)-1).max() < 1e-3: p, q = q, p
    b = len(V); V += p.tolist(); o = 0
    for m in L:
        for t in range(m-2):
            a = [o+t, o+t+1, o+t+2]; w = np.cross(p[a[1]]-p[a[0]], p[a[2]]-p[a[0]])
            if np.dot(w, q[a[0]]) < 0: a = [a[0], a[2], a[1]]
            if np.linalg.norm(w) > 0: F.append([b+z for z in a])
        o += m
    faces += 1; k += 2
print('bad', len(bad), bad[:3])
V = np.array(V); print('faces', faces, 'v', len(V), 'tri', len(F), 'mm', (V.min(0)*1000).round(2), (V.max(0)*1000).round(2))
json.dump(dict(V=(V*1000).round(5).tolist(), F=F), open(sys.argv[2], 'w'))
