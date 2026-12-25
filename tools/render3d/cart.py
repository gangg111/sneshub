import os; exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'lib.py')).read())
out, pct, samples = argv[0], int(argv[1]), int(argv[2])
g = plastic('g', (.42,.42,.42), .4, .5, radius=.05)
w, h = 10, 8
o = prism('cart', outline(w, h, .16, 28, rt=(2.2, 2.08)), 0, 1, g, bevel=.2, seg=6)
cut(o, prism('lab', outline(8.4, 6.0, .16), .9, 2, None, (0, h/2-.18*h-3.0, 0)))       # label recess: 8-92 %, 18-93 %
for k in range(4): cut(o, box('gr', 5.4, .1, .9, 2, None, (0, h/2-.42-k*.2, 0), r=.045, bevel=0))
for s in (-1, 1): cut(o, box('side', .1, 3.2, .93, 2, None, (s*4.62, -1.6, 0), r=.045, bevel=0))
area((-7,8,9), (0,0,1), 3.5, 1250); area((8,-3,8), (0,0,1), 7, 170); area((0,9,2.2), (0,2,1), 9, 260, sy=1)
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam
cam.location = (0,0,20); cam.data.type = 'ORTHO'; cam.data.ortho_scale = 10
setup(1000, 800, pct, samples, .25); sc.view_settings.view_transform = 'Standard'; sc.view_settings.look = 'None'
shoot(out+'.png')
