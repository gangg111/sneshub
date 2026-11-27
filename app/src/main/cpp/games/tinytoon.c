/*
 * Tiny Toon Adventures: Buster Busts Loose! (USA, Konami 1993), LoROM 1 MB (8 Mbit,
 * header checksum $5606) -- the user's dump.
 *
 * WRAM ($7E0000+):
 *   $008E lives, BCD 16-bit (HUD "x03"; 3 at the start; a 1UP stops at 99, $8086A5)
 *         lost at $80EF2A / $80AF43 (football): SED / LDA $8E / SEC / SBC #$0001 / STA $8E
 *   $009E hearts now, $009C the most (3; 1 fewer per difficulty step, $80A407)
 *   $0068 stage (0 = 1), $006A stars, $006C difficulty
 *   $1A0E-$1A18 the option screen's button functions (A B X Y L R; 0 none, 1 dash,
 *         2 jump, 3 drop kick) -- R not on dash breaks the train jump (see the hub notes)
 * Controls (default): B jump, X/Y drop kick, L/R dash. START pauses.
 * Mods: invincibility keeps the hearts full in RAM every frame (knockback stays; falls
 * still cost a life); infinite lives = SBC #$0001 -> #$0000 at both places (Pro Action
 * Replay 80EF2C00 + 80AF4500, LoROM: no bank switching).
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0x226487afu}, {1, 0xc80c40aau}, {2, 0x35e29d7fu}};
const GameSig game_sig = {1024, sig_banks, 3};

const GameOption game_options[] = {
    {0, 0},
};

static uint8_t* g_ram;
static int invincible, infinite_lives;

static void apply_cheats(void) { core_cheats(infinite_lives ? "80EF2C00+80AF4500" : ""); }

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) {
  g_ram = ram; (void)b1; (void)b2;
  if (invincible && ram[0x9C] && ram[0x9C] <= 8 && ram[0x9E] < ram[0x9C]) ram[0x9E] = ram[0x9C];
}
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; }
void game_on_power(uint8_t* ram) { g_ram = ram; apply_cheats(); }

static int bcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static int lives_get(void) { return g_ram ? bcd(g_ram[0x8E]) : 0; }
static void lives_set(int n) { if (g_ram) { n = n < 1 ? 1 : n > 99 ? 99 : n; g_ram[0x8E] = (uint8_t)((n / 10) << 4 | n % 10); g_ram[0x8F] = 0; } }
static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; }
static int inf_get(void) { return infinite_lives; }
static void inf_set(int on) { infinite_lives = on; apply_cheats(); }

const GameMod game_mods[] = {
    {"lives", "Życia", MOD_STEPPER, 1, 99, 0, 0, lives_get, lives_set},
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, 0, inv_get, inv_set},
    {"infinite_lives", "Nieskończone życia", MOD_TOGGLE, 0, 1, 1, 0, inf_get, inf_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
