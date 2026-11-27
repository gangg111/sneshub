/* SNES Hub: what the hub knows about each game it has a module for (title, year,
   publisher, description, controls, tags, mods). Text only; the pictures are made on the
   phone from the player's own dump (ArtGen.kt with hub/art.json). */
window.NESHUB_CATALOG = {
  aladdin: { title: "Disney's Aladdin", year: 1993, by: "Capcom", labelBg: "#000000",
    desc: { pl: "Uliczny złodziejaszek Aladyn ucieka strażnikom przez dachy i targi Agrabahu, wchodzi do Jaskini Cudów, odlatuje na magicznym dywanie i w końcu staje do walki z Dżafarem. Rzuca jabłkami, skacze po markizach i linach, a klejnoty wymienia u kupca.",
            en: "Aladdin, a street thief, runs from the guards across the rooftops and markets of Agrabah, enters the Cave of Wonders, flies off on the magic carpet and finally faces Jafar. He throws apples, bounces off awnings and ropes, and trades gems with a merchant." },
    controls: { pl: "Krzyżak ruch (w dół kucanie, w górę wspinanie), B skok, A rzut jabłkiem. START pauza.",
                en: "D-pad moves (down crouches, up climbs), B jumps, A throws an apple. START pauses." },
    tags: ["noSlowdown"], mods: ["lives", "apples", "invincible", "infiniteLives", "infiniteApples"] },
  alien3: { title: "Alien 3", year: 1993, by: "Acclaim / Probe", shell: "#4a4d52", labelBg: "#000000",
    desc: { pl: "Ripley rozbija się na Fiorinie 161, więziennej planecie pełnej obcych. W misjach trzeba ratować więźniów, naprawiać instalacje i palić jaja, przemierzając korytarze, szyby wentylacyjne i rury z karabinem pulsacyjnym, granatnikiem i miotaczem ognia. Na terminalach czeka mapa i zadania.",
            en: "Ripley crash-lands on Fiorina 161, a prison planet crawling with aliens. The missions are to rescue prisoners, repair the machinery and burn the eggs, through corridors, air ducts and pipes, with a pulse rifle, a grenade launcher and a flame thrower. The terminals hold the map and the orders." },
    controls: { pl: "Krzyżak ruch, A strzał, B skok, X zmiana broni, L/R i Y przegląd broni na pasku, SELECT mapa. START pauza.",
                en: "D-pad moves, A fires, B jumps, X switches weapon, L/R and Y page through the weapons on the bar, SELECT shows the map. START pauses." },
    tags: ["noSlowdown"], mods: ["energy", "invincible", "infiniteAmmo"] },
  stargate: { title: "Stargate", year: 1995, by: "Acclaim", labelBg: "#000000",
    desc: { pl: "Pułkownik Jack O'Neil przechodzi przez Gwiezdne Wrota na pustynną planetę Abydos, gdzie bóg Ra trzyma ludzi w niewoli. Burza piaskowa rozdziela go z oddziałem i dalej walczy sam z wojownikami Ra, misja po misji.",
            en: "Colonel Jack O'Neil steps through the Stargate onto Abydos, a desert planet where the god Ra keeps people enslaved. A sandstorm separates him from his squad, and he fights Ra's warriors alone, mission by mission." },
    controls: { pl: "Krzyżak ruch, Y strzał (długi ogień przegrzewa broń), X granat, B skok, SELECT ekran misji. START pauza.",
                en: "D-pad moves, Y fires (long bursts overheat the gun), X throws a grenade, B jumps, SELECT shows the mission screen. START pauses." },
    tags: ["noSlowdown"], mods: ["lives", "grenades", "invincible", "infiniteLives", "infiniteGrenades", "noOverheat"] },
};
