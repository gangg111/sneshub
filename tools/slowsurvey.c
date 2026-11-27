/* Slowdown survey for a SNES game. Many SNES games read the pad in their NMI every frame
 * even when the main loop is late, so "frames without a pad read" misses slowdown; this
 * looks at where the 65816 is when a frame ends instead.
 *   slowsurvey rom.sfc frames [seed]
 * Random play (fuzz-like, START every 600 frames); env MODS=a,b as in fuzz, LOAD=state
 * (start from it), OUT=dir. Prints the 12 most frequent bank:PC at frame end -- the game's
 * wait-for-NMI loop is at the top. With WAIT=lo-hi (24-bit hex, e.g. 80A0F0-80A0F8) it
 * counts frames ending outside that range (= the game had not finished its frame) and
 * writes pictures of the first few runs of them. NMI=<hex bank:PC of the NMI entry>: a frame
 * ending there counts where the NMI interrupted the game (read from the stack).  SNES_OPT=snes9x_overclock_cycles=max ... */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gbcplayer.h"
#include "game.h"
unsigned s9x_pc(void);
unsigned s9x_sp(void);
#include "libretro.h"
static void ppm(const char* p, const uint32_t* px) { FILE* o = fopen(p, "wb"); if (!o) return; fprintf(o, "P6\n256 224\n255\n"); for (int i = 0; i < GBC_SCREEN_PIXELS; ++i) { fputc(px[i]>>16&255,o); fputc(px[i]>>8&255,o); fputc(px[i]&255,o);} fclose(o); }
typedef struct { unsigned pc; long n; } Hit;
static Hit hits[65536]; static int nh;
static int cmph(const void* a, const void* b) { long x = ((const Hit*)a)->n, y = ((const Hit*)b)->n; return x < y ? 1 : x > y ? -1 : 0; }
int main(int argc, char** argv) {
  if (argc < 3) { fprintf(stderr, "slowsurvey rom frames [seed]\n"); return 2; }
  FILE* f = fopen(argv[1], "rb"); if (!f) return 1; fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
  uint8_t* rom = malloc(n); fread(rom, 1, n, f); fclose(f);
  long frames = atol(argv[2]); srand(argc > 3 ? atoi(argv[3]) : 1);
  hub_detect(rom, n);
  char err[128]; GbcEmu* e = gbc_open(rom, n, 48000, err, sizeof err); if (!e) { puts(err); return 1; }
  if (getenv("LOAD") && *getenv("LOAD")) { size_t z = gbc_state_size(); uint8_t* b = malloc(z); FILE* q = fopen(getenv("LOAD"), "rb"); if (!q || fread(b, 1, z, q) != z || !gbc_state_load(e, b, z)) { puts("load failed"); return 1; } fclose(q); }
  if (getenv("MODS")) { char m[256]; snprintf(m, sizeof m, "%s", getenv("MODS")); char* sv;
    for (char* k = strtok_r(m, ",", &sv); k; k = strtok_r(0, ",", &sv)) { int i = gbc_mod_find(k); if (i >= 0) gbc_mod_set(i, 1); } }
  /* WAIT=lo-hi[,lo-hi...]: the game's idle loop(s) */
  unsigned lo[8], hi[8]; int nw = 0;
  if (getenv("WAIT")) for (const char* w = getenv("WAIT"); nw < 8 && sscanf(w, "%x-%x", &lo[nw], &hi[nw]) == 2; ++nw) { w = strchr(w, ','); if (!w) { ++nw; break; } ++w; }
  int wait = nw > 0;
  static uint32_t px[GBC_SCREEN_PIXELS]; static int16_t pcm[8192];
  long late = 0, runs = 0, run = 0, pics = 0; uint32_t held = 0; int hold = 0;
  for (long fr = 0; fr < frames; ++fr) {
    if (hold-- <= 0) { held = 0; hold = 4 + rand() % 36; int d = rand() % 10;
      if (d < 6) held |= GBC_BUTTON_RIGHT; else if (d < 7) held |= GBC_BUTTON_LEFT;
      if (rand() % 3 == 0) held |= GBC_BUTTON_B; if (rand() % 3 == 0) held |= GBC_BUTTON_A; if (rand() % 4 == 0) held |= GBC_BUTTON_Y; }
    uint32_t b = held; if (fr % 600 < 3) b |= GBC_BUTTON_START;
    gbc_set_buttons(e, b);
    gbc_run_frame(e, px, pcm, 4096);
    unsigned pc = s9x_pc();
    /* a frame that ends on the NMI entry (NMI=addr, the vector's target): where was the game? */
    if (getenv("NMI") && pc == strtoul(getenv("NMI"), 0, 16)) {
      const uint8_t* ram = retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM); unsigned sp = s9x_sp();
      pc = ram[(sp + 2) & 0x1FFFF] | ram[(sp + 3) & 0x1FFFF] << 8 | ram[(sp + 4) & 0x1FFFF] << 16;
    }
    int i = 0; while (i < nh && hits[i].pc != pc) ++i;
    if (i == nh && nh < 65536) hits[nh++].pc = pc;
    if (i < nh) hits[i].n++;
    if (wait) {
      int idle = 0; for (int k = 0; k < nw; ++k) idle |= pc >= lo[k] && pc <= hi[k];
      if (!idle) { late++; if (run++ == 0) { runs++; if (getenv("OUT") && pics < 8) { char p[512]; snprintf(p, sizeof p, "%s/late_%ld_%06X.ppm", getenv("OUT"), fr, pc); ppm(p, px); pics++; } } }
      else run = 0;
    }
  }
  qsort(hits, nh, sizeof hits[0], cmph);
  for (int i = 0; i < nh && i < 12; ++i) printf("%06X %6.2f%%\n", hits[i].pc, 100.0 * hits[i].n / frames);
  if (wait) printf("frames ending outside the idle loop%s: %ld of %ld (%.2f%%), in %ld runs\n", nw > 1 ? "s" : "", late, frames, 100.0 * late / frames, runs);
  return 0;
}
