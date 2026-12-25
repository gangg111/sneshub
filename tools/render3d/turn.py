import os; B = os.path.dirname(os.path.abspath(__file__)); S = os.path.dirname(B)
exec(open(B + '/lib.py').read()); exec(open(S + '/imp/load.py').read())
out, pct, samples = argv[0], int(argv[1]), int(argv[2]); want = argv[3].split(','); FONT = B + '/chakra.ttf'; W, H = 1500, 1200
SKIP |= {131937}; build(dict(F=[], I=[D['root']['I'][1]]), 'root', Matrix(), None, '')
body_ = plastic('body', (.60,.585,.55), .42, .22); panel = plastic('panel', (.125,.13,.14), .42, .3); rim = plastic('rim', (.36,.36,.365), .35, .15)
btn = plastic('btn', (.20,.20,.215), .36, .2); dark = plastic('dk', (.03,.03,.035), .42, .2); pin = plastic('pin', (.3,.3,.3), .3, .1); black = plastic('bk', (.004,.004,.005), .7, 0)
light = plastic('lt', (.52,.52,.53), .5, 0); ink = plastic('ink', (.09,.09,.105), .5, 0)
MAP = {'175119': body_, '175108': black, '175131': panel, '175135': dark, '175130': dark, '175109': dark, '175132': panel, '175134': panel, '175120': btn, '175121': btn, 'None': rim, '175118': dark}
flap, power = [], []
for o in OBJ:
    o.data.transform(o.matrix_world); o.matrix_world = Matrix(); n = o.name.split('/')[-1]
    for i, m in enumerate(o.data.materials): o.data.materials[i] = MAP.get(m.name.split()[0], body_)
    if '86956' in n:
        power.append(o)
        for i in range(len(o.data.materials)): o.data.materials[i] = btn
    if '65480' in n or '84843' in n: flap.append(o)
for p in OBJ[0].data.polygons:      # the round recess of the maker's badge disappears into the panel
    c = p.center
    if 6.9 < c.x < 7.8 and 8.1 < c.y < 9.6 and c.z > 2.9: p.material_index = [i for i, m in enumerate(OBJ[0].data.materials) if m == panel][0]
# the flap: the dark faces inside the slot, split off the body
import bmesh
o = OBJ[0]; di = [i for i, m in enumerate(o.data.materials) if m == dark]; f = o.copy(); f.data = o.data.copy(); sc.collection.objects.link(f); flap.append(f)
def inslot(p): c = p.calc_center_median(); return p.material_index in di and 2 < c.x < 7.7 and 6 < c.y < 7.1 and c.z > 2.85
for ob, keep in ((o, False), (f, True)):
    bm = bmesh.new(); bm.from_mesh(ob.data); bmesh.ops.delete(bm, geom=[p for p in bm.faces if inslot(p) != keep], context='FACES'); bm.to_mesh(ob.data); bm.free()
box('u1', 5.9, 1.2, 2.3, 2.5, black, (4.84, 6.55, 0)); box('u2', 1.3, 1.5, 2.3, 2.5, black, (2.7, 4, 0)); box('u3', 1.3, 1.5, 2.3, 2.5, black, (6.99, 4, 0))
bpy.context.view_layer.update(); dg = bpy.context.evaluated_depsgraph_get()
def on(x, y): ok, p, n, *_ = sc.ray_cast(dg, Vector((x, y, 9)), Vector((0,0,-1))); return p, n if n.z > 0 else -n
for v in OBJ[0].data.vertices:      # flatten what is left of that recess to the panel's curve
    if 6.75 < v.co.x < 7.85 and 8.0 < v.co.y < 9.65 and 2.9 < v.co.z: v.co.z = on(6.5, v.co.y)[0].z
OBJ[0].data.update(); bpy.context.view_layer.update(); dg = bpy.context.evaluated_depsgraph_get()
def put(ob, x, y, up=.006):
    p, n = on(x, y); X = Vector((1,0,0)); Y = n.cross(X).normalized(); X = Y.cross(n); m = Matrix((X, Y, n)).transposed().to_4x4(); m.translation = p + n*up; ob.matrix_world = m; return ob
lab = [('SNES HUB', .62, 3.35, 2.02, ink, 1.08), ('POWER', .17, 2.7, 3.09, light, 1.05), ('EJECT', .17, 4.84, 3.09, light, 1.05), ('RESET', .17, 6.99, 3.09, light, 1.05)]
for s, z, x, y, m, sp in lab: put(text(s, z, (0,0,0), m, sp), x, y)
for k, c in enumerate(((.62,.012,.02), (.78,.44,.01), (.015,.27,.07), (.02,.055,.45))):
    m = plastic('dot%d' % k, c, .18, 0, .8); bpy.ops.mesh.primitive_uv_sphere_add(segments=48, ring_count=24, radius=.15); d = bpy.context.object; d.data.materials.append(m); d.data.transform(Matrix.Diagonal((1,1,.4,1))); bpy.ops.object.shade_smooth(); put(d, 6.15 + k*.4, 2.02, 0)
C = Vector((4.83, 6, 1.6))
area((-1.5,3,12), (4.8,6,1.5), 4, 1050, (1,.955,.89)); area((13,-2,7), (4.8,5,1), 6, 130, (.8,.88,1)); area((4.8,16,7), (4.8,8,2), 9, 480, (.9,.94,1), 2.5); area((4,-9,4), (4.8,1,1), 7, 210)
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam
e = math.radians(29); cam.location = C + Vector((0, -math.cos(e), math.sin(e)))*24; cam.rotation_euler = (C-cam.location).to_track_quat('-Z','Y').to_euler(); cam.data.lens = 80
sc.render.resolution_x, sc.render.resolution_y = W, H; bpy.context.view_layer.update()
def frame():
    q = [world_to_camera_view(sc, cam, v.co) for o in OBJ for v in o.data.vertices]; return min(v.x for v in q), max(v.x for v in q), min(v.y for v in q), max(v.y for v in q)
a = frame(); cam.data.lens *= .97/(a[1]-a[0]); a = frame(); cam.data.shift_x = (a[0]+a[1])/2-.5; cam.data.shift_y = ((a[2]+a[3])/2-.5)*H/W
print('FRAME', [round(v, 4) for v in frame()])
setup(W, H, pct, samples)
crest = {}
for i in range(29):
    x = 2.0 + i*(7.68-2.0)/28; y = 5.6
    while y < 6.5:
        p, n = on(x, y); 
        if n.y > .25: break
        y += .01
    crest['c%02d' % i] = tuple(on(x, y-.01)[0])
crest['back'] = (4.84, 6.98, 3.01); crest['L'] = (2.12, 6.5, 3.05); crest['R'] = (7.56, 6.5, 3.05)
print('PROJ', json.dumps(proj(cam, crest, W, H)))
# ---- the turn: the console rotates under the fixed lights; every angle is fitted to the frame, standing on the same line
from bpy_extras.view3d_utils import region_2d_to_vector_3d
def pix(px, py):                              # front-view pixel -> point on the model
    fr = cam.data.view_frame(scene=sc); xs = [v.x for v in fr]; ys = [v.y for v in fr]
    l = Vector((min(xs)+(max(xs)-min(xs))*px/W, max(ys)-(max(ys)-min(ys))*py/H, fr[0].z)); M = cam.matrix_world
    return sc.ray_cast(dg, M.translation, (M @ l - M.translation).normalized())[1].copy()
FL = [([(132,640),(172,616),(180,622),(182,634),(142,659),(132,660)], (4,46)), ([(278,500),(300,500),(300,538),(278,538)], (-30,0))]
F3 = [([pix(*p) for p in poly], [pix(p[0]+d[0], p[1]+d[1]) for p in poly]) for poly, d in FL]
f0 = frame(); lens0, sx0, sy0 = cam.data.lens, cam.data.shift_x, cam.data.shift_y
lights = {o for o in sc.objects if o.type in ('LIGHT', 'CAMERA')}; piv = bpy.data.objects.new('piv', None); sc.collection.objects.link(piv); piv.location = C; bpy.context.view_layer.update()
for o in list(sc.objects):
    if o not in lights and o != piv and o.parent is None: o.parent = piv; o.matrix_parent_inverse = piv.matrix_world.inverted()
def frame():
    q = [world_to_camera_view(sc, cam, o.matrix_world @ v.co) for o in OBJ for v in list(o.data.vertices)[::3]]; return min(v.x for v in q), max(v.x for v in q), min(v.y for v in q), max(v.y for v in q)
info = {}
for a in [float(x) for x in argv[4].split(',')]:
    piv.rotation_euler = (0, 0, math.radians(a)); cam.data.lens, cam.data.shift_x, cam.data.shift_y = lens0, sx0, sy0; bpy.context.view_layer.update()
    b = frame(); cam.data.lens *= min(1, .97/(b[1]-b[0])); bpy.context.view_layer.update()
    b = frame(); cam.data.shift_x += (b[0]+b[1])/2-.5; cam.data.shift_y += (b[2]-f0[2])*H/W; bpy.context.view_layer.update()
    R = piv.matrix_world @ Matrix.Translation(-C)
    def P(v): c = world_to_camera_view(sc, cam, R @ v); return [round(c.x*W, 1), round((1-c.y)*H, 1)]
    info['%g' % a] = dict(box=[round(v, 4) for v in frame()], fix=[[[P(v) for v in A], [P(v) for v in B_]] for A, B_ in F3])
    shoot('%s_%g.png' % (out, a))
print('INFO', json.dumps(info))
