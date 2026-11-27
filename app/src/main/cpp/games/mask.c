/*
 * The Mask (USA, Black Pearl / THQ 1995), LoROM 2 MB (16 Mbit, header checksum $5253)
 * -- the user's dump.
 *
 * WRAM ($7E0000+):
 *   $0095 lives (HUD "x3", one digit; start = the options' lives + 2, $8080ED)
 *   $18AF health, BCD 16-bit ("500"); a hit at $80B1BE subtracts the enemy's damage;
 *         falling out sets it to $FFFF ($808550)
 *   $008F mask power, BCD 16-bit ("M 500")
 *   $010E / $0110 / $0112: the game's own cheat mode (options: A B X Y L R L A B):
 *         infinite lives (skips DEC $95 at $808565), no damage (skips the hit at $80B1BE),
 *         infinite mask power ($80A21F)
 * The mods set those flags every frame while on (and clear them once when off).
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0x1718ea29u}, {1, 0x4f9e2228u}, {2, 0xba57fb81u}};
const GameSig game_sig = {2048, sig_banks, 3};

const GameOption game_options[] = {
    {0, 0},
};

static uint8_t* g_ram;
static int invincible, infinite_lives, infinite_power, clear_pending;

static void flag(uint8_t* ram, int at, int on) { ram[at] = (uint8_t)on; ram[at + 1] = 0; }

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  g_ram = ram; (void)b1; (void)b2;
  if (infinite_lives) flag(ram, 0x10E, 1);
  if (invincible) flag(ram, 0x110, 1);
  if (infinite_power) flag(ram, 0x112, 1);
  if (clear_pending) {
    if (!infinite_lives) flag(ram, 0x10E, 0);
    if (!invincible) flag(ram, 0x110, 0);
    if (!infinite_power) flag(ram, 0x112, 0);
    clear_pending = 0;
  }
}
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; }
void game_on_power(uint8_t* ram) { g_ram = ram; }

static int lives_get(void) { return g_ram ? g_ram[0x95] : 0; }
static void lives_set(int n) { if (g_ram) g_ram[0x95] = (uint8_t)(n < 1 ? 1 : n > 9 ? 9 : n); }
static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; clear_pending = 1; }
static int inf_get(void) { return infinite_lives; }
static void inf_set(int on) { infinite_lives = on; clear_pending = 1; }
static int pw_get(void) { return infinite_power; }
static void pw_set(int on) { infinite_power = on; clear_pending = 1; }

const GameMod game_mods[] = {
    {"lives", "Życia", MOD_STEPPER, 1, 9, 0, 0, lives_get, lives_set},
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, 0, inv_get, inv_set},
    {"infinite_lives", "Nieskończone życia", MOD_TOGGLE, 0, 1, 1, 0, inf_get, inf_set},
    {"infinite_power", "Nieskończona moc maski", MOD_TOGGLE, 0, 1, 1, 0, pw_get, pw_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
