How the console and cartridge pictures in hub/menu.html were made (Blender 4.3 in proot Debian).
A record of the steps: the scripts expect a working directory S with bl/ (lib, console, cart, chakra.ttf)
and imp/ (load, m.json), and insert.py replaces the OLD drawn console, so it runs once on menu.html 0.8.0.

1. unzip the SketchUp model; python3 -I skp2json.py <unzipped> S/imp/m.json   (the .skp is not in git)
2. blender -b --factory-startup -P console.py -- S/bl/z 100 140 closed,open; its PROJ line -> S/bl/crest.json
3. blender -b --factory-startup -P cart.py -- S/bl/cart_f 80 150
4. python3 insert.py   (from the repository root)

Since 0.10.0 (these insert scripts, too, ran once, on menu.html 0.9.0):
- cartridge: `gmsh -2 -format stl -bin -o front.stl cart_step.geo` (c.step = the CAD model, not in git), then cart.py, insert_cart.py
- the turn: turn.py = console.py plus a list of angles (22 degrees in full quality, 14 steps in between at 60 %), then insert_turn.py
- NES Hub's cartridge: sldprt2json.py reads the mesh out of a SolidWorks part (its Contents/DisplayLists stream, raw deflate), then cart_nes.py

## The cabinet of "All games"

Same picture as in NES Hub: `blender -b --factory-startup -P cabinet.py -- cab.png 100 44`, then
`python3 insert_cabinet.py cab.png` from the repository root (written for the menu of 0.10.5).
