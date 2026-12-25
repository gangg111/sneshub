import bpy, json, re, math
from mathutils import Matrix, Vector
from mathutils.geometry import tessellate_polygon
D = json.load(open(S + '/imp/m.json'))
def colour(mid):
    t = D['xml'].get(D['mats'].get(str(mid), ''), ''); m = re.search(r'colorRed="(\d+)" colorGreen="(\d+)" colorBlue="(\d+)"', t)
    return tuple(int(v)/255 for v in m.groups()) if m else (.8,.8,.8)
MATS = {}
def material(mid):
    if mid not in MATS:
        m = bpy.data.materials.new('%s %s' % (mid, D['mats'].get(str(mid), 'brak'))); m.use_nodes = True; p = m.node_tree.nodes['Principled BSDF']
        p.inputs['Base Color'].default_value = (*[c**2.2 for c in colour(mid)], 1); p.inputs['Roughness'].default_value = .42; MATS[mid] = m
    return MATS[mid]
def mat4(t):
    m = Matrix(((t[0],t[1],t[2],t[9]),(t[3],t[4],t[5],t[10]),(t[6],t[7],t[8],t[11]),(0,0,0,1)))
    if len(t) > 12 and t[12] not in (0, 1):
        for r in range(3):
            for c in range(3): m[r][c] /= t[12]
    return m
OBJ = []
SKIP = {87477, 132091}      # pads, maker's wordmark
def build(e, name, M, inh, path):
    if e['F']:
        ids = {k: i for i, k in enumerate(e['V'])}; vs = [tuple(v) for v in e['V'].values()]; fs, mi, order = [], [], []
        for loops, m, b, pl in e['F']:
            L = [[ids[str(v)] for v in l] for l in loops]; flat = [v for l in L for v in l]; mm = m if str(m) in D['mats'] else inh
            if mm not in order: order.append(mm)
            if len(L) == 1 and len(L[0]) <= 4: tris = [tuple(L[0])]
            else: tris = [tuple(flat[i] for i in t) for t in tessellate_polygon([[Vector(vs[v]) for v in l] for l in L])]
            n = Vector(pl[:3])
            for t in tris:
                if len(set(t)) < 3: continue
                a, q, c = (Vector(vs[t[i]]) for i in (0,1,2))
                if (q-a).cross(c-a).dot(n) < 0: t = tuple(reversed(t))
                fs.append(t); mi.append(order.index(mm))
        me = bpy.data.meshes.new(name); me.from_pydata(vs, [], fs)
        for m in order: me.materials.append(material(m))
        me.polygons.foreach_set('material_index', mi); me.validate(); me.update()
        for p in me.polygons: p.use_smooth = True
        me.set_sharp_from_angle(angle=math.radians(35))
        o = bpy.data.objects.new(path + '/' + name, me); bpy.context.scene.collection.objects.link(o); o.matrix_world = M; OBJ.append(o)
    for n, (did, t, m) in enumerate(e['I']):
        if did in SKIP: continue
        c = D['defs'][str(did)]; build(c, '%d_%s' % (did, c['name']), M @ mat4(t), m if str(m) in D['mats'] else inh, '%s/%d.%d' % (path, n, did))
