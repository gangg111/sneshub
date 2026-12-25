# The turn of the console: frames from console.py (r_<angle>.png, ri_-22.png) into hub/menu.html
import io, base64, re, json
from PIL import Image, ImageDraw, ImageFilter
S = '/tmp/claude-0/s/588001861741/scratchpad'
def info(f): return json.loads(next(l for l in open(S + '/bl/' + f) if l.startswith('INFO'))[5:])
def load(path, fixes):
    im = Image.open(path).convert('RGBA'); k = im.width / 1500
    for A, B in fixes:                        # the same two modelling flaws, wherever the angle puts them
        dx, dy = [round(sum(b[i]-a[i] for a, b in zip(A, B))/len(A)*k) for i in (0, 1)]
        m = Image.new('L', im.size, 0); ImageDraw.Draw(m).polygon([(x*k, y*k) for x, y in A], fill=255); m = m.filter(ImageFilter.GaussianBlur(1.2*k))
        src = Image.new('RGBA', im.size); src.paste(im, (-dx, -dy)); im = Image.composite(src, im, m)
    return im
def uri(i, q):
    b = io.BytesIO(); i.save(b, 'webp', quality=q, method=6, alpha_quality=90); return 'data:image/webp;base64,' + base64.b64encode(b.getvalue()).decode()
mid, idle = info('rmid.log'), info('ridle.log')
F = [uri(load(S + '/bl/ri_-22.png', idle['-22']['fix']), 86)] + [uri(load(S + '/bl/r_%s.png' % a, mid[a]['fix']), 74) for a in sorted(mid, key=float)]
print(len(F), 'klatek, KB', [len(f)//1024 for f in F], sum(map(len, F))//1024)
p = 'hub/menu.html'; s = open(p, encoding='utf-8').read()
def sub(o, n):
    global s
    assert s.count(o) == 1, (s.count(o), o[:80]); s = s.replace(o, n)
sub('.flycart { position: absolute;', '''/* the console seen from the side while it waits (class turned): frames 0-1200 of the render, i.e. 100 px above and below the svg frame */
.console-wrap .turn { position: absolute; left: 0; top: -10%; width: 100%; height: 120%; z-index: 3; pointer-events: none; display: none; }
.console-wrap.turned .turn { display: block; }
.console-wrap.turned svg { visibility: hidden; }
.flycart { position: absolute;''')
sub('      <div class="slotmark" id="slotmark"></div>', '      <canvas class="turn" id="turn" width="1500" height="1200" aria-hidden="true"></canvas>\n      <div class="slotmark" id="slotmark"></div>')
sub('\ndrawConsole();\n', '''\ndrawConsole();
/* The console stands half in profile; choosing a cartridge turns it to face the player, where
   the svg layers (slot, flap, POWER) take over. Frame 0 = 22 degrees, frame N = the front. */
const TURN = %s;
const turn = { pics: null, at: TURN.length, raf: 0 };
function drawTurn(k) {
  turn.at = k;
  const con = $("console"), side = !!turn.pics && k < TURN.length;
  if (side) { const c = $("turn").getContext("2d"); c.clearRect(0, 0, 1500, 1200); c.drawImage(turn.pics[k], 0, 0, 1500, 1200); }
  con.classList.toggle("turned", side);
}
function turnTo(to, ms) {
  cancelAnimationFrame(turn.raf);
  const from = turn.at;
  if (!turn.pics || from === to) return;
  if (matchMedia("(prefers-reduced-motion: reduce)").matches) { drawTurn(to); return; }
  let t0 = 0;
  const step = now => {
    t0 = t0 || now;
    const x = Math.min(1, (now - t0) / ms), k = Math.round(from + (to - from) * x * x * (3 - 2 * x));
    if (k !== turn.at) drawTurn(k);
    if (x < 1) turn.raf = requestAnimationFrame(step);
  };
  turn.raf = requestAnimationFrame(step);
}
// without the frames the console simply stays facing the player
Promise.all(TURN.map(async src => { const i = new Image(); i.src = src; await i.decode(); return createImageBitmap(i); }))
  .then(p => { turn.pics = p; if (!busy) drawTurn(0); }).catch(e => console.warn("turn", e));
''' % json.dumps(F))
sub('  const T = 1500, tHover = .45,', '  turnTo(TURN.length, 620);                          // faces the player before the cartridge arrives (T * tHover)\n  const T = 1500, tHover = .45,')
sub('  $("console").classList.remove("on", "shake", "open");', '  $("console").classList.remove("on", "shake", "open"); turnTo(0, 620);')
open(p, 'w', encoding='utf-8').write(s)
