/* Scripted probe of a SNES game (the hub's module picked by the ROM signature):
 *   sx rom.sfc 'tok tok ...'          env SEED=n for rnd
 *  N:BTNS   run N frames holding BTNS: A B X Y, q=L w=R, s=SELECT S=START, U D < > (d-pad), - none
 *  rnd:N    N frames of random play   shot:f.ppm   save:f   load:f   fr (print frame)
 *  ram:addr,len  (addr = offset in the 128 KiB WRAM, i.e. $7E0000+addr)   poke:addr=val
 *  w16:addr=val (16-bit little-endian)   gg:CODE+CODE (core_cheats)   mod:key=val   get:key
 *  snap, then keep:dec|inc|eq|ne|<hex value> narrows candidates over the WRAM;  cands
 * At exit: the longest run of identical frames ("still"). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gbcplayer.h"
#include "game.h"
#include "libretro.h"
#define WRAM 0x20000
static uint32_t px[GBC_SCREEN_PIXELS]; static int16_t pcm[8192];
static long frame; static GbcEmu* e; static uint8_t* ram;
static uint8_t snapv[WRAM], cand[WRAM];
static long st_same, st_best, st_at; static uint32_t st_last;
static uint32_t btn(const char* s) { uint32_t b = 0; for (; *s; s++) switch (*s) {
  case 'A': b |= GBC_BUTTON_A; break; case 'B': b |= GBC_BUTTON_B; break; case 'X': b |= GBC_BUTTON_X; break; case 'Y': b |= GBC_BUTTON_Y; break;
  case 'q': b |= GBC_BUTTON_L; break; case 'w': b |= GBC_BUTTON_R; break;
  case 's': b |= GBC_BUTTON_SELECT; break; case 'S': b |= GBC_BUTTON_START; break;
  case 'U': b |= GBC_BUTTON_UP; break; case 'D': b |= GBC_BUTTON_DOWN; break; case '<': b |= GBC_BUTTON_LEFT; break; case '>': b |= GBC_BUTTON_RIGHT; break; } return b; }
static void run(long n, uint32_t b) { while (n--) { gbc_set_buttons(e, b); gbc_run_frame(e, px, pcm, 4096); frame++;
  uint32_t h = 2166136261u; for (int i = 0; i < GBC_SCREEN_PIXELS; i += 7) h = (h ^ px[i]) * 16777619u;
  if (h == st_last) { if (++st_same > st_best) { st_best = st_same; st_at = frame; } } else st_same = 0; st_last = h; } }
static void ppm(const char* p) { FILE* f = fopen(p, "wb"); fprintf(f, "P6\n256 224\n255\n"); for (int i = 0; i < GBC_SCREEN_PIXELS; i++) { fputc(px[i] >> 16 & 255, f); fputc(px[i] >> 8 & 255, f); fputc(px[i] & 255, f); } fclose(f); }
int main(int argc, char** argv) {
  if (argc < 3) { fprintf(stderr, "sx rom 'script'\n"); return 2; }
  FILE* f = fopen(argv[1], "rb"); if (!f) return 1; fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
  uint8_t* rom = malloc(n); fread(rom, 1, n, f); fclose(f);
  const char* id = hub_detect(rom, n); fprintf(stderr, "module %s\n", id ? id : "(generic)");
  char err[128]; e = gbc_open(rom, n, 48000, err, sizeof err); if (!e) { puts(err); return 1; }
  ram = retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM); memset(cand, 1, sizeof cand);
  srand(getenv("SEED") ? atoi(getenv("SEED")) : 1);
  char* s = strdup(argv[2]); char* sv;
  for (char* t = strtok_r(s, " \n", &sv); t; t = strtok_r(0, " \n", &sv)) {
    char* c = strchr(t, ':');
    if (!strcmp(t, "fr")) printf("frame %ld\n", frame);
    else if (!strcmp(t, "snap")) memcpy(snapv, ram, WRAM);
    else if (!strcmp(t, "cands")) { int k = 0; for (int i = 0; i < WRAM; i++) if (cand[i]) { if (k++ < 80) printf("%05X=%02X ", i, ram[i]); } printf("(%d)\n", k); }
    else if (!c) fprintf(stderr, "? %s\n", t);
    else if (!strncmp(t, "rnd:", 4)) { long m = atol(c + 1); static uint32_t b; while (m--) { if (frame % 8 == 0) b = (uint32_t)rand() & 0x3CF7; run(1, b); } }
    else if (!strncmp(t, "shot:", 5)) ppm(c + 1);
    else if (!strncmp(t, "save:", 5)) { size_t z = gbc_state_size(); uint8_t* b = malloc(z); gbc_state_save(e, b, z); FILE* q = fopen(c + 1, "wb"); fwrite(b, 1, z, q); fclose(q); free(b); }
    else if (!strncmp(t, "load:", 5)) { size_t z = gbc_state_size(); uint8_t* b = malloc(z); FILE* q = fopen(c + 1, "rb"); if (!q || fread(b, 1, z, q) != z || !gbc_state_load(e, b, z)) puts("load failed"); if (q) fclose(q); free(b); }
    else if (!strncmp(t, "ram:", 4)) { unsigned a, l = 1; sscanf(c + 1, "%x,%u", &a, &l); printf("[%ld] %05X:", frame, a); for (unsigned i = 0; i < l && a + i < WRAM; i++) printf(" %02X", ram[a + i]); puts(""); }
    else if (!strncmp(t, "poke:", 5)) { unsigned a, v; sscanf(c + 1, "%x=%x", &a, &v); ram[a] = v; }
    else if (!strncmp(t, "w16:", 4)) { unsigned a, v; sscanf(c + 1, "%x=%x", &a, &v); ram[a] = v & 255; ram[a + 1] = v >> 8; }
    else if (!strncmp(t, "gg:", 3)) core_cheats(c + 1);
    else if (!strncmp(t, "mod:", 4)) { char k[64]; int v; sscanf(c + 1, "%63[^=]=%d", k, &v); int i = gbc_mod_find(k); if (i < 0) printf("no mod %s\n", k); else gbc_mod_set(i, v); }
    else if (!strncmp(t, "get:", 4)) { int i = gbc_mod_find(c + 1); printf("[%ld] %s=%d\n", frame, c + 1, i < 0 ? -1 : gbc_mod_get(i)); }
    else if (!strncmp(t, "keep:", 5)) { for (int i = 0; i < WRAM; i++) { int o = snapv[i], v = ram[i], ok = 0;
        if (!strcmp(c + 1, "dec")) ok = v < o; else if (!strcmp(c + 1, "inc")) ok = v > o; else if (!strcmp(c + 1, "eq")) ok = v == o; else if (!strcmp(c + 1, "ne")) ok = v != o;
        else ok = v == (int)strtol(c + 1, 0, 16);
        cand[i] &= ok; } memcpy(snapv, ram, WRAM); }
    else run(atol(t), btn(c + 1));
  }
  fprintf(stderr, "longest still %ld frames, ending %ld\n", st_best, st_at);
  return 0;
}
