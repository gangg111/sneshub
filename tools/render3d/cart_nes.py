import os; exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'lib.py')).read())
from mathutils import Matrix
out, pct, samples, stl = argv[0], int(argv[1]), int(argv[2]), argv[3]
g = plastic('g', (.42,.42,.42), .4, .4, radius=.03); k = plastic('k', (.012,.012,.012), .8, 0)
j = json.load(open(stl)); k_ = 10/108                      # outside up, connector down
me = bpy.data.meshes.new('c'); me.from_pydata([(-(x-46)*k_, -(z+35)*k_, 1.06-y*k_) for x, y, z in j['V']], [], j['F']); me.materials.append(g)
import bmesh
bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-4); bm.to_mesh(me); bm.free()
for p in me.polygons: p.use_smooth = True
me.set_sharp_from_angle(angle=math.radians(28)); o = bpy.data.objects.new('c', me); sc.collection.objects.link(o)
area((-6,8,10), (0,0,1), 3.5, 1250); area((8,-3,8), (0,0,1), 7, 170); area((0,9,3), (0,2,1.4), 9, 260, sy=1)
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam
cam.location = (0,0,20); cam.data.type = 'ORTHO'; cam.data.ortho_scale = 10
setup(1280, 830, pct, samples, .25); sc.view_settings.view_transform = 'Standard'; sc.view_settings.look = 'None'
shoot(out+'.png')
