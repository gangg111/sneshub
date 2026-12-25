How the console and cartridge pictures in hub/menu.html were made (Blender 4.3 in proot Debian).
A record of the steps: the scripts expect a working directory S with bl/ (lib, console, cart, chakra.ttf)
and imp/ (load, m.json), and insert.py replaces the OLD drawn console, so it runs once on menu.html 0.8.0.

1. unzip the SketchUp model; python3 -I skp2json.py <unzipped> S/imp/m.json   (the .skp is not in git)
2. blender -b --factory-startup -P console.py -- S/bl/z 100 140 closed,open; its PROJ line -> S/bl/crest.json
3. blender -b --factory-startup -P cart.py -- S/bl/cart_f 80 150
4. python3 insert.py   (from the repository root)
