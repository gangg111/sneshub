/* Soak test: random play for many frames.  fuzz rom.sfc frames [seed]
 * Reports frozen screens (identical frames for 10 s while inputs change; how long after
 * a START press it froze -- a pause), lag frames (no pad read) and the longest lag run.
 * START every 600 frames keeps menus and game-over screens moving.
 * env: MODS=a,b (toggles on, as the app)  PAUSE=<hex WRAM offset> (print the game's pause
 * flag at each freeze)  OUT=dir (pictures of freezes that are no pause, SAVEAT/DUMPAT)
 *      LAGLOG=1 (a line per lag frame)  SAVEAT=fr (state after frame fr, then stop)  DUMPAT=fr (picture, then stop)  PADLOG=fr (buttons from fr) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gbcplayer.h"
#include "game.h"
#include "libretro.h"
static uint32_t hashf(const uint32_t* p) { uint32_t h = 2166136261u; for (int i = 0; i < GBC_SCREEN_PIXELS; i += 7) h = (h ^ p[i]) * 16777619u; return h; }
static void ppm(const char* p, const uint32_t* px) { FILE* o = fopen(p, "wb"); if (!o) return; fprintf(o, "P6\n256 224\n255\n"); for (int i = 0; i < GBC_SCREEN_PIXELS; ++i) { fputc(px[i]>>16&255,o); fputc(px[i]>>8&255,o); fputc(px[i]&255,o);} fclose(o); }
int main(int argc, char** argv) {
  if (argc < 3) { fprintf(stderr, "fuzz rom frames [seed]\n"); return 2; }
  FILE* f = fopen(argv[1], "rb"); if (!f) return 1; fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
  uint8_t* rom = malloc(n); fread(rom, 1, n, f); fclose(f);
  long frames = atol(argv[2]); unsigned seed = argc > 3 ? atoi(argv[3]) : 1; srand(seed);
  { const char* id = hub_detect(rom, n); fprintf(stderr, "module %s\n", id ? id : "generic"); }
  char err[128]; GbcEmu* e = gbc_open(rom, n, 48000, err, sizeof err);
  if (!e) { puts(err); return 1; }
  if (getenv("MODS")) { char m[256]; snprintf(m, sizeof m, "%s", getenv("MODS")); char* sv;
    for (char* k = strtok_r(m, ",", &sv); k; k = strtok_r(0, ",", &sv)) { int i = gbc_mod_find(k); if (i >= 0) gbc_mod_set(i, 1); else fprintf(stderr, "no mod %s\n", k); } }
  const char* out = getenv("OUT");
  uint8_t* ram = retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
  static uint32_t px[GBC_SCREEN_PIXELS]; static int16_t pcm[8192];
  long lag = 0, maxlag = 0, run = 0, freezes = 0, same = 0, start_edge = -100000, freeze_edge = 0;
  uint32_t last = 0, held = 0, prevb = 0; int hold = 0;
  for (long fr = 0; fr < frames; ++fr) {
    if (hold-- <= 0) {           /* new random chord, held 4-40 frames, biased to play */
      held = 0; hold = 4 + rand() % 36;
      int d = rand() % 10;
      if (d < 5) held |= GBC_BUTTON_RIGHT; else if (d < 6) held |= GBC_BUTTON_LEFT;
      if (rand() % 3 == 0) held |= GBC_BUTTON_UP; else if (rand() % 4 == 0) held |= GBC_BUTTON_DOWN;
      if (rand() % 2) held |= GBC_BUTTON_TURBO_B;
      if (rand() % 3 == 0) held |= GBC_BUTTON_A;
      if (rand() % 3 == 0) held |= GBC_BUTTON_Y;
      if (rand() % 5 == 0) held |= GBC_BUTTON_X;
      if (rand() % 8 == 0) held |= rand() % 2 ? GBC_BUTTON_L : GBC_BUTTON_R;
      if (rand() % 60 == 0) held |= GBC_BUTTON_START;
      if (rand() % 200 == 0) held |= GBC_BUTTON_SELECT;
    }
    uint32_t b = held;
    if (fr % 600 < 3) b |= GBC_BUTTON_START;
    if ((b & ~prevb) & GBC_BUTTON_START) start_edge = fr;
    if (getenv("PADLOG") && fr >= atol(getenv("PADLOG"))) printf("PAD %ld %x\n", fr, b);
    prevb = b;
    gbc_set_buttons(e, b);
    uint64_t g0 = gbc_game_frames(e);
    gbc_run_frame(e, px, pcm, 4096);
    if (getenv("SAVEAT") && fr == atol(getenv("SAVEAT")) && out) { char p[512]; snprintf(p, sizeof p, "%s/st_%ld.bin", out, fr); size_t z = gbc_state_size(); uint8_t* sb = malloc(z); gbc_state_save(e, sb, z); FILE* o = fopen(p, "wb"); fwrite(sb, 1, z, o); fclose(o); return 0; }
    if (getenv("DUMPAT") && fr == atol(getenv("DUMPAT")) && out) { char p[512]; snprintf(p, sizeof p, "%s/dump_%ld.ppm", out, fr); ppm(p, px); return 0; }
    if (gbc_game_frames(e) == g0) { lag++; if (++run > maxlag) maxlag = run; if (getenv("LAGLOG")) printf("LAG %ld\n", fr); } else run = 0;
    uint32_t h = hashf(px);
    if (h == last) {
      if (++same == 1) freeze_edge = start_edge;
      if (same == 600) {
        long d = fr - 599 - freeze_edge;
        freezes++; printf("frozen screen 10 s at frame %ld (START pressed %ld frames before it froze)", fr, d);
        if (getenv("PAUSE")) printf(" pause flag $%s=%02X", getenv("PAUSE"), ram[strtol(getenv("PAUSE"), 0, 16)]);
        puts("");
        if (d > 3 && out) { char p[512]; snprintf(p, sizeof p, "%s/frz_%u_%ld.ppm", out, seed, fr); ppm(p, px); }
      }
    } else same = 0;
    last = h;
  }
  printf("seed=%u frames=%ld (%.1f min) frozen10s=%ld lag=%.2f%% longest_lag=%ld\n", seed, frames, frames / 3606.0, freezes, 100.0 * lag / frames, maxlag);
  return 0;
}
