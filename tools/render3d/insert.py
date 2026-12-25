import io, base64, re, json
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
S = '/tmp/claude-0/s/588001861741/scratchpad'
def uri(i, q=88, aq=92):
    b = io.BytesIO(); i.save(b, 'webp', quality=q, method=6, alpha_quality=aq); return 'data:image/webp;base64,' + base64.b64encode(b.getvalue()).decode()
# ---- console: 1500x1200 px, shown through the frame "0 100 1500 1000"
cl = Image.open(S + '/bl/z_closed.png').convert('RGBA'); on = Image.open(S + '/bl/z_open.png').convert('RGBA'); W, H = cl.size; assert (W, H) == (1500, 1200)
RECT = (280, 270, 1205, 620)                  # the part rendered with the flap and the POWER slider taken out
op = cl.copy(); op.paste(on.crop(RECT), RECT[:2])
def clone(im, poly, dx, dy):                  # two small modelling flaws, covered with the plastic beside them
    m = Image.new('L', (W, H), 0); ImageDraw.Draw(m).polygon(poly, fill=255); m = m.filter(ImageFilter.GaussianBlur(1.2))
    src = Image.new('RGBA', (W, H)); src.paste(im, (-dx, -dy)); return Image.composite(src, im, m)
def fix(im): return clone(clone(im, [(132, 640), (172, 616), (180, 622), (182, 634), (142, 659), (132, 660)], 4, 46), [(278, 500), (300, 500), (300, 538), (278, 538)], -30, 0)
op, cl = fix(op), fix(cl)
def tag(i, bb, id=''):
    return '<image%s x="%d" y="%d" width="%d" height="%d" href="%s"/>' % (id and ' id="%s"' % id, bb[0], bb[1], bb[2]-bb[0], bb[3]-bb[1], uri(i))
def cut(im, m):
    a = Image.fromarray(np.minimum(np.array(m), np.array(im.getchannel('A')))); r = im.copy(); r.putalpha(a); bb = a.getbbox(); return r.crop(bb), bb
d = np.abs(np.array(cl).astype(int) - np.array(op))[..., :3].max(2)
def moved(x0, y0, x1, y1, th):                # a moving part = where the two renders differ
    m = np.zeros((H, W), np.uint8); m[y0:y1, x0:x1] = (d[y0:y1, x0:x1] > th) * 255
    return Image.fromarray(m).filter(ImageFilter.MedianFilter(7)).filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.MinFilter(9)).filter(ImageFilter.GaussianBlur(.7))
flap = moved(335, 285, 1170, 385, 14); power = moved(300, 460, 500, 590, 45); print('klapka', flap.getbbox(), 'power', power.getbbox())
crest = json.loads(open(S + '/bl/crest.json').read()); C = [crest[k] for k in sorted(crest) if k[0] == 'c']        # the slot's front edge
m = Image.new('L', (W*2, H*2), 0); ImageDraw.Draw(m).polygon([(0, C[0][1]*2), *[(x*2, y*2) for x, y in C], (W*2, C[-1][1]*2), (W*2, H*2), (0, H*2)], fill=255); m = m.resize((W, H), Image.LANCZOS)
ob = op.getbbox(); back = tag(op.crop(ob), ob) + tag(*cut(cl, flap), 'flap')
front = tag(*cut(op, m)) + tag(*cut(cl, power), 'power')
# ---- cartridge: light and shade only
c = Image.open(S + '/bl/cart_f.png').convert('RGBA'); g = np.array(c.convert('RGB').convert('L')).astype(float); al = np.array(c)[..., 3] / 255
h, w = g.shape; lab = np.zeros((h, w), bool); lab[int(.165*h):int(.945*h), int(.065*w):int(.935*w)] = True
med = np.median(g[(al > .99) & ~lab]); print('plastik', med)
dd = (g - med) * 1.1; yy, xx = np.mgrid[0:h, 0:w]; dd += 14*(.5 - yy/h)
o = np.where(dd < 0, np.clip(-dd/med*1.15, 0, 1), np.clip(dd/(255-med)*.95, 0, 1)); v = np.where(dd < 0, 0., 1.)
o[al < .98] = 0; o[int(.21*h):int(.90*h), int(.11*w):int(.89*w)] = 0
P = np.array(Image.fromarray((v*o).astype(np.float32)).resize((640, 512), Image.LANCZOS)); O = np.clip(np.array(Image.fromarray(o.astype(np.float32)).resize((640, 512), Image.LANCZOS)), 0, 1)
col = np.where(O > .002, np.clip(P/np.maximum(O, .002), 0, 1), 0)
cart = uri(Image.fromarray(np.dstack([col*255]*3 + [O*255]).round().astype(np.uint8)), 70, 60)
print('KB: tyl %d przod %d kartridz %d' % (len(back)//1024, len(front)//1024, len(cart)//1024))
# ---- menu.html
p = 'hub/menu.html'; s = open(p, encoding='utf-8').read()
def sub(o, n, cnt=1):
    global s
    assert s.count(o) == cnt, (s.count(o), o[:80]); s = s.replace(o, n)
def one(pat, new):
    global s
    s, n = re.subn(pat, lambda m: new, s, flags=re.S | re.M); assert n == 1, (pat, n)
one(r'^const CONSOLE_BACK = .*?;$', 'const CONSOLE_BACK = %s;' % json.dumps(back)); one(r'^const CONSOLE_FRONT = .*?;$', 'const CONSOLE_FRONT = %s;' % json.dumps(front))
one(r'/\* The console: hub/console\.svg.*?\*/', '''/* The console is a 3D render (webp), made by tools/render3d in Blender, in the frame
   "0 100 1500 1000". BACK: the body with an open, dark slot, and the flap that covers it.
   FRONT: everything below the slot's front edge and the POWER slider. On insert the flap
   folds in and the cartridge sinks between the two layers. */''')
one(r'left: 22\.8%; width: 53\.44%; top: 31\.14%; height: 0; \}   /\*.*?\*/', 'left: 24.13%; width: 51.93%; top: 27.5%; height: 0; }   /* the slot: x 362-1141, front edge y 375 */')
sub('(41 / 700);   // band: back edge y 257, front edge y 298', '(50 / 1000);   // slot: back edge y 325, front edge y 375')
sub('/* the two red flaps of the slot fold inward', '/* the flap of the slot folds inward')
sub('viewBox="50 80 1250 700"', 'viewBox="0 100 1500 1000"', 2)
sub('width: min(820px, 100%, 70vh); margin-inline: auto; aspect-ratio: 1250 / 700;', 'width: min(690px, 100%, 58vh); margin-inline: auto; aspect-ratio: 1500 / 1000;')
s = s.replace('#layer11 path', '#flap').replace('#layer16', '#power')
sub('translateY(-7px); filter: brightness(1.25)', 'translateY(-4px); filter: brightness(1.25)')
sub('/* power = the left button (layer 16): pressed in and lit when the game starts */', '/* POWER slides up and lights when the game starts */')
sub("  // a copy of the cartridge travels in the console's stacking context: above the back", "  // a copy of the cartridge travels inside the console element: above the back")
sub('const A = app.getBoundingClientRect(), r =', 'const A = con.getBoundingClientRect(), r ='); sub('con = $("console"), app = $("app");', 'con = $("console");'); sub('app.appendChild(fly);', 'con.appendChild(fly);')
i = s.index('.cart .body { position: absolute; inset: 0;'); j = s.index('.cart .label img { width: 86%;')
s = s[:i] + '''/* 16-bit cartridge: round top corners, grip grooves, big front label. The game's plastic
   colour (--shell) lies under one render of a blank cartridge reduced to its light and shade
   (white / black with alpha), so every colour gets the same moulded, grained plastic. */
.cart .body { position: absolute; inset: 0; border-radius: 22% 22% 1.6% 1.6% / 26% 26% 2% 2%; box-shadow: 0 18px 30px rgba(0,0,0,.55);
  background: url("CART") center / 100% 100%, var(--shell, #a6a6b0); }
/* the sticker, sunk into the moulded recess; its gloss is the ::after */
.cart .label { position: absolute; left: 8.6%; right: 8.6%; top: 18.8%; bottom: 7.8%; border-radius: 1.6% / 2.2%;
  overflow: hidden; display: grid; place-items: center; background: var(--label-bg, #111); }
.cart .label::after { content: ""; position: absolute; inset: 0; border-radius: inherit; pointer-events: none;
  background: linear-gradient(112deg, rgba(255,255,255,.20), rgba(255,255,255,.07) 30%, transparent 30.6% 62%, rgba(255,255,255,.05) 80%, transparent);
  box-shadow: inset 0 3px 5px rgba(0,0,0,.55), inset 2px 0 4px rgba(0,0,0,.3), inset 0 -1px 0 rgba(255,255,255,.22), inset 0 0 0 1px rgba(0,0,0,.35); }
'''.replace('CART', cart) + s[j:]
sub('.cart .arrow-emboss { display: none; }\n', '')
sub('.cart.sel .body { box-shadow: inset -6px 0 0 rgba(0,0,0,.08), inset 6px 0 0 rgba(255,255,255,.25), 0 24px 40px', '.cart.sel .body { box-shadow: 0 24px 40px')
sub('<div class="body"></div><div class="ridges"></div><div class="label"><span>', '<div class="body"></div><div class="label"><span>')
sub('<div class="body"></div><div class="ridges"></div>\n', '<div class="body"></div>\n'); sub('</div><div class="arrow-emboss"></div>`', '</div>`')
sub('grid-area: console; width: min(100%, 62vh); }', 'grid-area: console; width: min(100%, 52vh); margin-bottom: 10vh; }   /* unfolded screen: not on the very edge */')
sub('  #shelf .console-wrap { width: min(100%, 74vh); }', '  #shelf .console-wrap { width: min(100%, 62vh); margin-bottom: 0; }')
assert not re.search(r'layer1[16]', s); open(p, 'w', encoding='utf-8').write(s)
