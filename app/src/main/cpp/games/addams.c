/*
 * The Addams Family (USA, Ocean 1992), LoROM 1 MB (8 Mbit, header checksum $BF9D)
 * -- the user's dump.
 *
 * WRAM ($7E0000+):
 *   $00AC lives, BCD (HUD "05"; 5 at the start), lost at $00CF64: SED / LDA $AC / SEC /
 *         SBC #$01 / STA $AC
 *   $00C3 hearts (2 at the start), a hit: LDA $C3 / BEQ / DEC A at $00CF3A / STA $C3
 * Controls: B jumps, START pauses.
 * Mods: invincibility = that DEC A -> NOP (the known Game Genie 3CA7-A467), infinite
 * lives = SBC #$01 -> #$00 (DDA1-A4A7), written as Pro Action Replay on the same bytes.
 */
#include <string.h>
#include "game.h"

static const GameBankCrc sig_banks[] = {{0, 0x735eb442u}, {1, 0xfc7089e4u}, {2, 0x1b844fcau}};
const GameSig game_sig = {1024, sig_banks, 3};

const GameOption game_options[] = {
    {0, 0},
};

static uint8_t* g_ram;
static int invincible, infinite_lives;

static void apply_cheats(void) {
  char codes[40] = "";
  if (invincible) strcat(codes, "00CF3AEA+");
  if (infinite_lives) strcat(codes, "00CF6B00+");
  size_t n = strlen(codes); if (n) codes[n - 1] = 0;
  core_cheats(codes);
}

void game_pre_frame(uint8_t* ram, uint32_t* b1, uint32_t* b2) { g_ram = ram; (void)b1; (void)b2; }
void game_post_frame(uint8_t* ram) { (void)ram; }
void game_after_load(uint8_t* ram) { g_ram = ram; }
void game_on_power(uint8_t* ram) { g_ram = ram; apply_cheats(); }

static int bcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static int lives_get(void) { return g_ram ? bcd(g_ram[0xAC]) : 0; }
static void lives_set(int n) { if (g_ram) { n = n < 1 ? 1 : n > 99 ? 99 : n; g_ram[0xAC] = (uint8_t)((n / 10) << 4 | n % 10); } }
static int inv_get(void) { return invincible; }
static void inv_set(int on) { invincible = on; apply_cheats(); }
static int inf_get(void) { return infinite_lives; }
static void inf_set(int on) { infinite_lives = on; apply_cheats(); }

const GameMod game_mods[] = {
    {"lives", "Życia", MOD_STEPPER, 1, 99, 0, 0, lives_get, lives_set},
    {"invincible", "Nieśmiertelność", MOD_TOGGLE, 0, 1, 1, 0, inv_get, inv_set},
    {"infinite_lives", "Nieskończone życia", MOD_TOGGLE, 0, 1, 1, 0, inf_get, inf_set},
};
const int game_mod_count = sizeof game_mods / sizeof game_mods[0];
