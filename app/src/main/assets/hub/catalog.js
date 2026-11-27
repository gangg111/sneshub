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
};
