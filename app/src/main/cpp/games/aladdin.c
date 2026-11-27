/*
 * Disney's Aladdin (USA, Capcom 1993), LoROM 1.25 MB (10 Mbit, header checksum $060A)
 * -- the user's dump.
 *
 * WRAM ($7E0000+):
 *   $0364 lives (the HUD shows $0364-1, at most 9; a 1UP stops at 100: CMP #$64 at
 *         $80AB2C/$83B764/$83BC97), $0363 = what the HUD last drew
 *   $0367 hearts ($0365 the most, 3 at the start), $0366 = HUD copy
 *   $0369 apples, BCD (10 at the start, a pick-up stops at 99), $0368 = HUD copy (the HUD
 *         redraws when they differ, $81F461)
 *   $036A gems, BCD; $035B continues
 * Controls: A throws an apple, B jumps. START pauses ($03F9 = 1 while paused).
 * Hit:   $838008 / $838024 (the second skips a hit while blinking): DEC $0367 at $838010
 *        and $838031, then knockback. Invincibility = both DEC -> LDA (Pro Action Replay
 *        838010AD + 838031AD): no heart lost, Aladdin still flinches. Falls still kill.
 * Lives: DEC $0364 at $81DC67 (hearts gone) and $81E837 (falling off) -> LDA.
 * Apples: the throw at $81CE4C ends in STA $0369 at $81CE5C -> LDA.
 * LoROM, no bank switching: the codes always hit their own bytes.
 * Slowdown: see game_options.
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0x7f8c4324u}, {1, 0xbd25ec17u}, {2, 0x88563423u}};
const GameSig game_sig = {1280, sig_banks, 3};

/* The game slows down now and then on the console too (enemies + apples on screen):
 * tools/slowsurvey (frames ending outside the idle loop $81BC6D-$81BC8F, NMI $00FFA4
 * looked through) 0.81% of frames in 46 short runs; "light" 0.26%, "compatible" 0. */
const GameOption game_options[] = {
    {"snes9x_overclock_cycles", "compatible"},
    {0, 0},
};

static uint8_t* g_ram;
static int invincible, infinite_lives, infinite_apples;

static void apply_cheats(void) {
  char codes[96] = "";
  if (invincible) strcat(codes, "838010AD+838031AD+");
  if (infinite_lives) strcat(codes, "81DC67AD+81E837AD+");
  if (infinite_apples) strcat(codes, "81CE5CAD+");
  size_t n = strlen(codes); if (n) codes[n - 1] = 0;
  core_cheats(codes);
}

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) { g_ram = ram; (void)b1; (void)b2; }
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; }
void game_on_power(uint8_t* ram) { g_ram = ram; apply_cheats(); }

static int bcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static int lives_get(void) { return g_ram ? g_ram[0x364] : 0; }
static void lives_set(int n) { if (g_ram) g_ram[0x364] = (uint8_t)(n < 1 ? 1 : n > 99 ? 99 : n); }
static int apples_get(void) { return g_ram ? bcd(g_ram[0x369]) : 0; }
static void apples_set(int n) { if (g_ram) { n = n < 0 ? 0 : n > 99 ? 99 : n; g_ram[0x369] = (uint8_t)((n / 10) << 4 | n % 10); } }
static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; apply_cheats(); }
static int inf_get(void) { return infinite_lives; }
static void inf_set(int on) { infinite_lives = on; apply_cheats(); }
static int ap_get(void) { return infinite_apples; }
static void ap_set(int on) { infinite_apples = on; apply_cheats(); }

const GameMod game_mods[] = {
    {"lives", "Życia", MOD_STEPPER, 1, 99, 0, 0, lives_get, lives_set},
    {"apples", "Jabłka", MOD_STEPPER, 0, 99, 0, 0, apples_get, apples_set},
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, 0, inv_get, inv_set},
    {"infinite_lives", "Nieskończone życia", MOD_TOGGLE, 0, 1, 1, 0, inf_get, inf_set},
    {"infinite_apples", "Nieskończone jabłka", MOD_TOGGLE, 0, 1, 1, 0, ap_get, ap_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
