/*
 * Stargate (USA, Acclaim 1995; Probe's game, reprogrammed for the SNES by Tantalus),
 * LoROM 2 MB (16 Mbit, header checksum $2C72) -- the user's dump.
 *
 * WRAM ($7E0000+):
 *   $02CE lives (5 at the start, STA at $81CF62; after a death $80826F LDA $02CE / BNE
 *         decides game over -- the decrement is not a plain DEC abs)
 *   $02D0 health, 16 bits ($0340 full, set at $81CF9F; first-aid kits add)
 *   $02D4 gun heat, 16 bits (rises while firing, stops at $1C00 = overheated)
 *   $02E0 grenades (HUD, 2 digits), $02E2 concussion grenades; thrown at $818AC9
 *         (DEC $02E2) / $818ACE (DEC $02E0)
 * Controls: Y fires, X throws a grenade, B jumps, START pauses.
 * Mods: health and lives are kept in RAM every frame (invincibility = full health,
 * infinite lives = never fewer than 5, so the game-over test never sees 0); grenades =
 * the two DEC -> LDA (Pro Action Replay on ROM, LoROM: no bank switching); no overheat
 * = heat cleared every frame (as the known 7E02D500).
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0xf12b3636u}, {1, 0x220ce0ebu}, {2, 0x46b43b03u}};
const GameSig game_sig = {2048, sig_banks, 3};

const GameOption game_options[] = {
    {0, 0},
};

#define HEALTH_FULL 0x0340

static uint8_t* g_ram;
static int invincible, infinite_lives, infinite_grenades, no_overheat;

static void apply_cheats(void) { core_cheats(infinite_grenades ? "818ACEAD+818AC9AD" : ""); }

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  g_ram = ram; (void)b1; (void)b2;
  /* only once the game is running: the start sets lives to 5 and health to full */
  if (invincible && (ram[0x2D0] | ram[0x2D1] << 8) && (ram[0x2D0] | ram[0x2D1] << 8) < HEALTH_FULL) {
    ram[0x2D0] = HEALTH_FULL & 255; ram[0x2D1] = HEALTH_FULL >> 8;
  }
  if (infinite_lives && ram[0x2CE] && ram[0x2CE] < 5) ram[0x2CE] = 5;
  if (no_overheat) { ram[0x2D4] = 0; ram[0x2D5] = 0; }
}
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; }
void game_on_power(uint8_t* ram) { g_ram = ram; apply_cheats(); }

static int lives_get(void) { return g_ram ? g_ram[0x2CE] : 0; }
static void lives_set(int n) { if (g_ram) g_ram[0x2CE] = (uint8_t)(n < 1 ? 1 : n > 9 ? 9 : n); }
static int gren_get(void) { return g_ram ? g_ram[0x2E0] : 0; }
static void gren_set(int n) { if (g_ram) g_ram[0x2E0] = (uint8_t)(n < 0 ? 0 : n > 99 ? 99 : n); }
static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; }
static int inf_get(void) { return infinite_lives; }
static void inf_set(int on) { infinite_lives = on; }
static int ig_get(void) { return infinite_grenades; }
static void ig_set(int on) { infinite_grenades = on; apply_cheats(); }
static int oh_get(void) { return no_overheat; }
static void oh_set(int on) { no_overheat = on; }

const GameMod game_mods[] = {
    {"lives", "Życia", MOD_STEPPER, 1, 9, 0, 0, lives_get, lives_set},
    {"grenades", "Granaty", MOD_STEPPER, 0, 99, 0, 0, gren_get, gren_set},
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, 0, inv_get, inv_set},
    {"infinite_lives", "Nieskończone życia", MOD_TOGGLE, 0, 1, 1, 0, inf_get, inf_set},
    {"infinite_grenades", "Nieskończone granaty", MOD_TOGGLE, 0, 1, 1, 0, ig_get, ig_set},
    {"no_overheat", "Broń się nie przegrzewa", MOD_TOGGLE, 0, 1, 1, 0, oh_get, oh_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
