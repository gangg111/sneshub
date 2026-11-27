/*
 * Alien 3 (USA, Acclaim / Probe 1993), LoROM 1 MB (8 Mbit, header checksum $AD7F)
 * -- the user's dump.
 *
 * WRAM ($7E0000+):
 *   $1242 energy in % (100 at the start; 0 = GAME OVER -- there are no lives, a
 *         password continues)
 *   $15D2/$15D4 pulse rifle rounds / clips, $15DA/$15DC grenade launcher, $15E2/$15E4
 *         flame thrower fuel / tanks (L/R and Y switch the HUD panel and weapon)
 *   $0F70..$0F75: the game's own cheat options (its pad-2 cheat mode):
 *         $0F70 = 1 invincibility, $0F72 = 2 no damage, $0F74 = 4 unlimited ammo
 * Controls: A fires, B jumps, X switches weapon, SELECT shows the map, START pauses.
 * The mods set those cheat bytes every frame while on (and clear them once when off).
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0x4abc3ca9u}, {1, 0xee4d4d65u}, {2, 0x3f265645u}};
const GameSig game_sig = {1024, sig_banks, 3};

const GameOption game_options[] = {
    {0, 0},
};

static uint8_t* g_ram;
static int invincible, infinite_ammo, clear_pending;

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  g_ram = ram; (void)b1; (void)b2;
  if (invincible) ram[0xF70] = 1;
  if (infinite_ammo) ram[0xF74] = 4;
  if (clear_pending) {
    if (!invincible) ram[0xF70] = 0;
    if (!infinite_ammo) ram[0xF74] = 0;
    clear_pending = 0;
  }
}
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; }
void game_on_power(uint8_t* ram) { g_ram = ram; }

static int energy_get(void) { return g_ram ? g_ram[0x1242] : 0; }
static void energy_set(int n) { if (g_ram) g_ram[0x1242] = (uint8_t)(n < 1 ? 1 : n > 100 ? 100 : n); }
static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; clear_pending = 1; }
static int ammo_get(void) { return infinite_ammo; }
static void ammo_set(int on) { infinite_ammo = on; clear_pending = 1; }

const GameMod game_mods[] = {
    {"energy", "Energia", MOD_STEPPER, 1, 100, 0, 0, energy_get, energy_set},
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, 0, inv_get, inv_set},
    {"infinite_ammo", "Nieskończona amunicja", MOD_TOGGLE, 0, 1, 1, 0, ammo_get, ammo_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
