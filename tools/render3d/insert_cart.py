# The cartridge of the menu: light and shade of the rendered shell over --shell, wide label
import io, base64, re
import numpy as np
from PIL import Image
S = '/tmp/claude-0/s/588001861741/scratchpad'
c = Image.open(S + '/bl/cart_n.png').convert('RGBA'); g = np.array(c.convert('RGB').convert('L')).astype(float); al = np.array(c)[..., 3] / 255; h, w = g.shape
med = np.median(g[al > .99]); print('plastik', med, c.size)
d = (g - med) * 1.15; o = np.where(d < 0, np.clip(-d/med*1.15, 0, 1), np.clip(d/(255-med)*1.0, 0, 1)); v = np.where(d < 0, 0., 1.)
o[al < .5] = 0
o[int(.085*h):int(.46*h), int(.12*w):int(.88*w)] = 0          # under the sticker
size = (900, 619); f = lambda a: np.array(Image.fromarray(a.astype(np.float32)).resize(size, Image.LANCZOS))
P, O = f(v*o), np.clip(f(o), 0, 1); col = np.where(O > .002, np.clip(P/np.maximum(O, .002), 0, 1), 0)
b = io.BytesIO(); Image.fromarray(np.dstack([col*255]*3 + [O*255]).round().astype(np.uint8)).save(b, 'webp', quality=70, method=6, alpha_quality=65)
cart = 'data:image/webp;base64,' + base64.b64encode(b.getvalue()).decode(); print('KB', len(cart)//1024)
p = 'hub/menu.html'; s = open(p, encoding='utf-8').read()
def sub(o, n):
    global s
    assert s.count(o) == 1, (s.count(o), o[:80]); s = s.replace(o, n)
sub('''  /* 16-bit cartridge proportions: wide, a little less tall */
  width: var(--w); height: calc(var(--w) * .8); margin-left: calc(var(--w) / -2); margin-top: calc(var(--w) * -.4);''', '''  /* the real shell: 128 x 88 mm */
  width: var(--w); height: calc(var(--w) * .6875); margin-left: calc(var(--w) / -2); margin-top: calc(var(--w) * -.34);''')
i = s.index('/* 16-bit cartridge: round top corners, grip grooves'); j = s.index('.cart .label::after {')
s = s[:i] + '''/* 16-bit cartridge (European / Japanese shell). The game's plastic colour (--shell) lies under
   one render of the blank shell (tools/render3d/cart.py, from a CAD model) reduced to its light
   and shade: white / black with alpha, so every colour gets the same moulded plastic. */
.cart .body { position: absolute; inset: 0; border-radius: 1.5% / 2.2%; box-shadow: 0 18px 30px rgba(0,0,0,.55);
  background: url("CART") center / 100% 100%, var(--shell, #a6a6b0); }
/* the sticker, sunk into the moulded recess; its gloss is the ::after */
.cart .label { position: absolute; left: 9.4%; right: 9.4%; top: 6.4%; bottom: 52.1%; border-radius: 3.6% / 10%;
  overflow: hidden; display: grid; place-items: center; background: var(--label-bg, #111); }
'''.replace('CART', cart) + s[j:]
sub('.cart .label img { width: 86%; image-rendering: pixelated; }', '.cart .label img { position: absolute; inset: 8% 7%; width: 86%; height: 84%; object-fit: contain; image-rendering: pixelated; }')
sub('.cart .label.pic { background: linear-gradient(180deg, rgba(0,0,0,.15), rgba(0,0,0,.55)), var(--pic) center / cover; }',
    '/* the title screen behind the logo, out of focus: it carries the same title */\n.cart .label.pic::before { content: ""; position: absolute; inset: -12%; background: var(--pic) center / cover; filter: blur(calc(var(--w) * .025)) brightness(.7) saturate(1.3); }')
sub('margin: 0; width: 100%; height: auto; aspect-ratio: 1 / .74;', 'margin: 0; width: 100%; height: auto; aspect-ratio: 128 / 88;')
sub('font-size: calc(var(--w) * .28);', 'font-size: calc(var(--w) * .18);')
open(p, 'w', encoding='utf-8').write(s)
