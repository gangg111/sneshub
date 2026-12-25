import os; exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'lib.py')).read())
from mathutils import Matrix
out, pct, samples, stl = argv[0], int(argv[1]), int(argv[2]), argv[3]
g = plastic('g', (.42,.42,.42), .4, .4, radius=.03); k = plastic('k', (.012,.012,.012), .8, 0)
bpy.ops.wm.stl_import(filepath=stl); o = bpy.context.object
o.data.transform(Matrix.Scale(10/128, 4))
o.data.materials.clear(); o.data.materials.append(g); bpy.ops.object.shade_smooth_by_angle(angle=math.radians(30))
box('dark', 9.3, 6.5, .3, .62, k, r=.1, bevel=0); box('back', 9.94, 6.82, .02, .12, k, r=.12, bevel=0)      # what the grips, the slot and the screw holes show
area((-6,8,10), (0,0,1), 3.5, 1250); area((8,-3,8), (0,0,1), 7, 170); area((0,9,3), (0,2,1.4), 9, 260, sy=1)
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam
cam.location = (0,0,20); cam.data.type = 'ORTHO'; cam.data.ortho_scale = 10
setup(1280, 880, pct, samples, .25); sc.view_settings.view_transform = 'Standard'; sc.view_settings.look = 'None'
shoot(out+'.png')
