/* Host check of the core: snestest rom.sfc frames outdir [every] [buttons-script]
 * Runs the ROM, writes frame_<n>.ppm every <every> frames (and the wide frame when the
 * line is wider than 256), prints audio samples per frame, lag frames, RAM hash.
 * Script "frame:hexmask,..." holds buttons from that frame on (GBC_BUTTON_* bits). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static double now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static double ft[200000];
static int cmpd(const void* a, const void* b) { double x = *(const double*)a, y = *(const double*)b; return x < y ? -1 : x > y; }
#include "gbcplayer.h"
static uint32_t px[GBC_SCREEN_PIXELS], wide[GBC_WIDE_MAX * GBC_SCREEN_HEIGHT]; static int16_t pcm[8192];
int gbc_rewind_depth(GbcEmu* e, size_t* bytes);
static uint32_t hashes[100000];
static void ppm(const char* p, const uint32_t* s, unsigned w) { FILE* f = fopen(p, "wb"); fprintf(f, "P6\n%u 224\n255\n", w); for (unsigned i = 0; i < w * 224; i++) { fputc(s[i] >> 16 & 255, f); fputc(s[i] >> 8 & 255, f); fputc(s[i] & 255, f); } fclose(f); }
int main(int argc, char** argv) {
  if (argc < 4) { fprintf(stderr, "snestest rom frames outdir [every] [script]\n"); return 2; }
  FILE* f = fopen(argv[1], "rb"); if (!f) return 1; fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
  uint8_t* rom = malloc(n); fread(rom, 1, n, f); fclose(f);
  char err[128]; GbcEmu* e = gbc_open(rom, n, 48000, err, sizeof err);
  if (!e) { printf("open failed: %s\n", err); return 1; }
  long frames = atol(argv[2]), every = argc > 4 ? atol(argv[4]) : 60, pcm_total = 0, pmin = 1 << 30, pmax = 0;
  const char* script = argc > 5 ? argv[5] : "";
  uint32_t b = 0;
  for (long fr = 0; fr < frames; fr++) {
    for (const char* s = script; *s; ) { long at = strtol(s, (char**)&s, 10); if (*s++ != ':') break; uint32_t m = strtoul(s, (char**)&s, 16); if (at == fr) b = m; if (*s == ',') s++; }
    gbc_set_buttons(e, b);
    double t0 = now_ms();
    int got = gbc_run_frame(e, px, pcm, 4096);
    if (fr < 200000) ft[fr] = now_ms() - t0;
    if (fr < 100000) hashes[fr] = gbc_ram_hash(e);
    if (fr > 10) { pcm_total += got; if (got < pmin) pmin = got; if (got > pmax) pmax = got; }
    if (every && fr % every == every - 1) {
      char p[600]; snprintf(p, sizeof p, "%s/frame_%05ld.ppm", argv[3], fr + 1); ppm(p, px, 256);
      unsigned w = gbc_wide_frame(e, wide); if (w) { snprintf(p, sizeof p, "%s/wide_%05ld.ppm", argv[3], fr + 1); ppm(p, wide, w); }
    }
  }
  if (getenv("TIMING")) {   /* per-frame time of gbc_run_frame (emulation + rewind history) */
    long m = frames < 200000 ? frames : 200000; double sum = 0, worst = 0; long over8 = 0;
    for (long i = 0; i < m; i++) { sum += ft[i]; if (ft[i] > worst) worst = ft[i]; if (ft[i] > 8) over8++; }
    qsort(ft, m, sizeof ft[0], cmpd);
    printf("frame time: mean %.2f ms, median %.2f, p99 %.2f, p99.9 %.2f, worst %.2f, >8 ms %ld of %ld\n", sum / m, ft[m / 2], ft[m * 99 / 100], ft[m * 999 / 1000], worst, over8, m);
  }
  if (getenv("REWIND")) {   /* REWIND=steps: step back, then name the frame whose RAM matches */
    size_t bytes; int depth = gbc_rewind_depth(e, &bytes);
    printf("history: %d entries, %.1f KB (%.1f KB each)\n", depth, bytes / 1024.0, depth ? bytes / 1024.0 / depth : 0);
    gbc_set_rewind(e, 1);
    for (long st = 1, want = atol(getenv("REWIND")); st <= want; st++) {
      gbc_run_frame(e, px, pcm, 4096);
      uint32_t h = gbc_ram_hash(e); long at = -1;
      for (long k = frames - 1; k >= 0; k--) if (k < 100000 && hashes[k] == h) { at = k; break; }
      if (st <= 3 || st % 50 == 0 || st == want) printf("step %ld -> RAM of frame %ld\n", st, at);
    }
    gbc_set_rewind(e, 0);
  }
  printf("frames %ld, game frames %llu (lag %lld), audio %.1f samples/frame (min %ld max %ld) = %.0f Hz, ram hash %08x, state %zu B, sram %zu B\n",
         frames, (unsigned long long)gbc_game_frames(e), (long long)frames - (long long)gbc_game_frames(e),
         (double)pcm_total / (frames - 11), pmin, pmax, (double)pcm_total / (frames - 11) * 60.0988, gbc_ram_hash(e), gbc_state_size(), gbc_sram_size(e));
  return 0;
}
