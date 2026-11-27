/*
 * Generic SNES core: gbcplayer.h API on top of the Snes9x libretro core (linked
 * statically into the same .so). Everything specific to one cartridge lives in
 * games/<name>.c behind game.h.  libretro cores are global, so
 * there is exactly one live GbcEmu at a time; gbc_open() closes any previous.
 *
 * Output: 256x224 ARGB_8888 (Snes9x crops the overscan); a hi-res (512 px) or NTSC
 * filtered frame is also kept whole (gbc_wide_frame). Audio: the DSP's ~32040 Hz,
 * resampled here to the 48000 Hz stereo s16 the app plays.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libretro.h"

#include "gbcplayer.h"
#include "game.h"

#ifdef GBC_HOST_TEST
#define LOG(...) fprintf(stderr, __VA_ARGS__)
#else
#include <android/log.h>
#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "snescore", __VA_ARGS__)
#endif

#define OUT_RATE 48000
#define WRAM_SIZE 0x20000
#define RW_SLOTS 600            /* one state every 2 frames -> 20 s, */
#define RW_POOL (64u << 20)     /* ... or less when 64 MB of changes fill up first */

struct GbcEmu {
  uint8_t* rom;
  size_t rom_size;
  uint32_t buttons;
  uint32_t turbo_tick;
  uint32_t buttons2;
  int rewinding;
  /* Rewind: a SNES state is ~800 KB, so the history keeps only what changed. rw_cur is
   * the newest saved state; each entry of the ring is (state XOR the one before it),
   * zero runs packed, in a byte pool. Stepping back = rw_cur ^= newest entry. */
  size_t rw_size;
  uint8_t *rw_cur, *rw_tmp, *rw_pool;
  int rw_have;                         /* rw_cur holds a state */
  size_t rw_off[RW_SLOTS], rw_len[RW_SLOTS];
  int rw_head, rw_count;               /* head = next slot; entries [head-count, head) */
  size_t rw_pos;                       /* where the next entry goes in the pool */
  uint32_t rw_tick;
  uint64_t game_frames;
  uint32_t frame[GBC_SCREEN_PIXELS];
  /* a line wider than 256 (hi-res 512, NTSC filter 602): kept whole for the screen, while
   * frame[] gets it narrowed to 256 (thumbnails, saves) */
  uint32_t wide[GBC_WIDE_MAX * GBC_SCREEN_HEIGHT];
  unsigned wide_w;
  int16_t* pcm_out;
  int pcm_cap, pcm_len;
  /* resampler: the core's rate -> OUT_RATE, linear, phase carried across frames */
  double in_rate, step, phase;
  int16_t last[2];
  uint8_t* sram_shadow;
  size_t sram_shadow_size;
};

/* $4016/$4017 and $4218-$421F reads, patched into Snes9x (tools/snes9x-joyreads.patch). */
extern unsigned s9x_joy_reads;
void s9x_power(void);   /* snes_glue.cpp */


static GbcEmu* g_emu;
static int g_core_inited;

static const struct { const char* k; const char* v; } kVars[] = {
    {"snes9x_overscan", "enabled"},   /* 224 lines, like a TV */
    {"snes9x_region", "auto"},
    {"snes9x_audio_interpolation", "gaussian"},   /* the console's own filter */
    {"snes9x_blargg", "disabled"},
    {"snes9x_hires_blend", "disabled"},
    {"snes9x_randomize_memory", "disabled"},   /* netplay and tests need the same RAM */
    /* Lift the 32-sprites-per-line limit: no vanishing sprites on a busy screen. */
    {"snes9x_reduce_sprite_flicker", "enabled"},
};

static void core_log(enum retro_log_level level, const char* fmt, ...) {
  if (level < RETRO_LOG_WARN) return;
  char buf[512];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof buf, fmt, ap);
  va_end(ap);
  LOG("snes9x: %s", buf);
}

/* Options the player sets in the menu (gbc_set_option), read by the core on its next frame. */
static struct { char k[48]; char v[48]; } g_user[8];
static int g_user_n;
static bool g_vars_dirty;

void gbc_set_option(const char* key, const char* value) {
  int i = 0;
  while (i < g_user_n && strcmp(g_user[i].k, key)) ++i;
  if (i == g_user_n) { if (g_user_n == 8) return; ++g_user_n; }
  snprintf(g_user[i].k, sizeof g_user[i].k, "%s", key);
  snprintf(g_user[i].v, sizeof g_user[i].v, "%s", value);
  g_vars_dirty = true;
}

static enum retro_pixel_format g_fmt = RETRO_PIXEL_FORMAT_RGB565;

static bool env_cb(unsigned cmd, void* data) {
  switch (cmd) {
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: {
      enum retro_pixel_format f = *(const enum retro_pixel_format*)data;
      if (f != RETRO_PIXEL_FORMAT_RGB565 && f != RETRO_PIXEL_FORMAT_XRGB8888) return false;
      g_fmt = f;
      return true;
    }
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
      ((struct retro_log_callback*)data)->log = core_log;
      return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:
      *(bool*)data = true;
      return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
      struct retro_variable* var = data;
      for (int i = 0; i < g_user_n; ++i)   /* the player's picture settings (NTSC) */
        if (!strcmp(var->key, g_user[i].k)) { var->value = g_user[i].v; return true; }
#ifdef GBC_HOST_TEST
      if (getenv("SNES_OPT")) {   /* "key=value;key=value" -- any core option, for tests */
        static char buf[512]; snprintf(buf, sizeof buf, "%s", getenv("SNES_OPT"));
        size_t kl = strlen(var->key);
        for (char* t = buf; t && *t; ) {
          char* end = strchr(t, ';');
          if (!strncmp(t, var->key, kl) && t[kl] == '=') {
            static char val[128]; size_t vl = end ? (size_t)(end - t - kl - 1) : strlen(t + kl + 1);
            snprintf(val, sizeof val, "%.*s", (int)vl, t + kl + 1); var->value = val; return true;
          }
          t = end ? end + 1 : NULL;
        }
      }
#endif
      for (const GameOption* o = game_options; o->key; ++o)   /* the game's own first */
        if (!strcmp(var->key, o->key)) { var->value = o->value; return true; }
      for (size_t i = 0; i < sizeof kVars / sizeof kVars[0]; ++i)
        if (!strcmp(var->key, kVars[i].k)) { var->value = kVars[i].v; return true; }
      var->value = NULL;
      return false;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
      *(bool*)data = g_vars_dirty; g_vars_dirty = 0;
      return true;
    default:
      return false;
  }
}

static inline uint32_t px565(uint16_t c) {
  uint32_t r = c >> 11, g = (c >> 5) & 63, b = c & 31;
  return 0xFF000000u | ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) | (b << 3 | b >> 2);
}
static inline uint32_t src_px(const void* row, unsigned x) {
  return g_fmt == RETRO_PIXEL_FORMAT_RGB565 ? px565(((const uint16_t*)row)[x]) : ((const uint32_t*)row)[x] | 0xFF000000u;
}
/* average of two pixels, per channel */
static inline uint32_t avg2(uint32_t a, uint32_t b) { return ((a & 0xFEFEFEFEu) >> 1) + ((b & 0xFEFEFEFEu) >> 1) + (a & b & 0x01010101u); }

static void video_cb(const void* data, unsigned w, unsigned h, size_t pitch) {
  if (!g_emu || !data) return; /* NULL = dupe: keep the previous frame */
  /* interlaced 448 lines: every other one (the screen is 224 high) */
  unsigned ystep = h > GBC_SCREEN_HEIGHT * 3 / 2 ? 2 : 1;
  unsigned lines = h / ystep; if (lines > GBC_SCREEN_HEIGHT) lines = GBC_SCREEN_HEIGHT;
  if (w > GBC_WIDE_MAX) w = GBC_WIDE_MAX;
  g_emu->wide_w = w > GBC_SCREEN_WIDTH ? w : 0;
  for (unsigned y = 0; y < GBC_SCREEN_HEIGHT; ++y) {
    uint32_t* dst = g_emu->frame + y * GBC_SCREEN_WIDTH;
    uint32_t* wd = g_emu->wide + y * w;
    if (y >= lines) {   /* rows the core did not send are black */
      for (unsigned x = 0; x < GBC_SCREEN_WIDTH; ++x) dst[x] = 0xFF000000u;
      if (g_emu->wide_w) for (unsigned x = 0; x < w; ++x) wd[x] = 0xFF000000u;
      continue;
    }
    const void* row = (const uint8_t*)data + (size_t)y * ystep * pitch;
    if (!g_emu->wide_w) { for (unsigned x = 0; x < w; ++x) dst[x] = src_px(row, x); continue; }
    for (unsigned x = 0; x < w; ++x) wd[x] = src_px(row, x);
    if (w == 512) for (unsigned x = 0; x < GBC_SCREEN_WIDTH; ++x) dst[x] = avg2(wd[2 * x], wd[2 * x + 1]);   /* hi-res: blend pairs */
    else for (unsigned x = 0; x < GBC_SCREEN_WIDTH; ++x) dst[x] = wd[(x * w + w / 2) / GBC_SCREEN_WIDTH];
  }
}

/* The core's samples -> OUT_RATE by linear interpolation between neighbours. */
static size_t audio_batch_cb(const int16_t* data, size_t frames) {
  GbcEmu* e = g_emu;
  if (!e || !e->pcm_out) return frames;
  for (size_t i = 0; i < frames; ++i) {
    int16_t l = data[2 * i], r = data[2 * i + 1];
    while (e->phase < 1.0) {   /* output samples falling between last and this one */
      if (e->pcm_len >= e->pcm_cap) break;
      double t = e->phase;
      e->pcm_out[e->pcm_len * 2] = (int16_t)(e->last[0] + (l - e->last[0]) * t);
      e->pcm_out[e->pcm_len * 2 + 1] = (int16_t)(e->last[1] + (r - e->last[1]) * t);
      e->pcm_len++;
      e->phase += e->step;
    }
    e->phase -= 1.0;
    e->last[0] = l; e->last[1] = r;
  }
  return frames;
}

static void audio_cb(int16_t l, int16_t r) {
  int16_t s[2] = {l, r};
  audio_batch_cb(s, 1);
}

static void input_poll_cb(void) {}

static int16_t input_state_cb(unsigned port, unsigned device, unsigned index, unsigned id) {
  (void)index;
  if (!g_emu || port > 1 || device != RETRO_DEVICE_JOYPAD) return 0;
  uint32_t b = port == 0 ? g_emu->buttons : g_emu->buttons2;
  switch (id) {
    case RETRO_DEVICE_ID_JOYPAD_A:      return !!(b & GBC_BUTTON_A);
    case RETRO_DEVICE_ID_JOYPAD_B:      return !!(b & GBC_BUTTON_B);
    case RETRO_DEVICE_ID_JOYPAD_X:      return !!(b & GBC_BUTTON_X);
    case RETRO_DEVICE_ID_JOYPAD_Y:      return !!(b & GBC_BUTTON_Y);
    case RETRO_DEVICE_ID_JOYPAD_L:      return !!(b & GBC_BUTTON_L);
    case RETRO_DEVICE_ID_JOYPAD_R:      return !!(b & GBC_BUTTON_R);
    case RETRO_DEVICE_ID_JOYPAD_SELECT: return !!(b & GBC_BUTTON_SELECT);
    case RETRO_DEVICE_ID_JOYPAD_START:  return !!(b & GBC_BUTTON_START);
    case RETRO_DEVICE_ID_JOYPAD_UP:     return !!(b & GBC_BUTTON_UP);
    case RETRO_DEVICE_ID_JOYPAD_DOWN:   return !!(b & GBC_BUTTON_DOWN);
    case RETRO_DEVICE_ID_JOYPAD_LEFT:   return !!(b & GBC_BUTTON_LEFT);
    case RETRO_DEVICE_ID_JOYPAD_RIGHT:  return !!(b & GBC_BUTTON_RIGHT);
    case RETRO_DEVICE_ID_JOYPAD_MASK: {   /* Snes9x asks for all buttons at once */
      int16_t m = 0;
      static const struct { unsigned id; uint32_t bit; } map[] = {
          {RETRO_DEVICE_ID_JOYPAD_A, GBC_BUTTON_A}, {RETRO_DEVICE_ID_JOYPAD_B, GBC_BUTTON_B},
          {RETRO_DEVICE_ID_JOYPAD_X, GBC_BUTTON_X}, {RETRO_DEVICE_ID_JOYPAD_Y, GBC_BUTTON_Y},
          {RETRO_DEVICE_ID_JOYPAD_L, GBC_BUTTON_L}, {RETRO_DEVICE_ID_JOYPAD_R, GBC_BUTTON_R},
          {RETRO_DEVICE_ID_JOYPAD_SELECT, GBC_BUTTON_SELECT}, {RETRO_DEVICE_ID_JOYPAD_START, GBC_BUTTON_START},
          {RETRO_DEVICE_ID_JOYPAD_UP, GBC_BUTTON_UP}, {RETRO_DEVICE_ID_JOYPAD_DOWN, GBC_BUTTON_DOWN},
          {RETRO_DEVICE_ID_JOYPAD_LEFT, GBC_BUTTON_LEFT}, {RETRO_DEVICE_ID_JOYPAD_RIGHT, GBC_BUTTON_RIGHT}};
      for (size_t i = 0; i < sizeof map / sizeof map[0]; ++i) if (b & map[i].bit) m |= (int16_t)(1 << map[i].id);
      return m;
    }
    default: return 0;
  }
}

/* A dump may carry a 512-byte copier header: size % 32 KiB == 512. */
static size_t header_skip(size_t size) { return size % 0x8000 == 512 ? 512 : 0; }

GbcEmu* gbc_open(const uint8_t* rom, size_t rom_size, int sample_rate,
                 char* err, size_t err_size) {
  (void)sample_rate; /* always OUT_RATE; Kotlin plays 48000 */
  if (g_emu) gbc_close(g_emu);
  if (rom_size < 0x8000 + header_skip(rom_size)) {
    if (err) snprintf(err, err_size, "not a SNES ROM image");
    return NULL;
  }
  GbcEmu* e = calloc(1, sizeof *e);
  if (!e || !(e->rom = malloc(rom_size))) {
    free(e);
    if (err) snprintf(err, err_size, "out of memory");
    return NULL;
  }
  memcpy(e->rom, rom, rom_size);
  e->rom_size = rom_size;
  g_emu = e;

  retro_set_environment(env_cb);
  retro_set_video_refresh(video_cb);
  retro_set_audio_sample(audio_cb);
  retro_set_audio_sample_batch(audio_batch_cb);
  retro_set_input_poll(input_poll_cb);
  retro_set_input_state(input_state_cb);
  if (!g_core_inited) { retro_init(); g_core_inited = 1; }

  struct retro_game_info info = {"/game.sfc", e->rom, e->rom_size, NULL};
  if (!retro_load_game(&info)) {
    if (err) snprintf(err, err_size, "snes9x rejected the rom");
    g_emu = NULL;
    free(e->rom);
    free(e);
    return NULL;
  }
  retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD);
  retro_set_controller_port_device(1, RETRO_DEVICE_JOYPAD);
  struct retro_system_av_info av;
  retro_get_system_av_info(&av);
  e->in_rate = av.timing.sample_rate > 0 ? av.timing.sample_rate : 32040.0;
  e->step = e->in_rate / OUT_RATE;
  e->rw_size = retro_serialize_size();
  e->rw_cur = malloc(e->rw_size); e->rw_tmp = malloc(e->rw_size);
  e->rw_pool = e->rw_cur && e->rw_tmp ? malloc(RW_POOL) : NULL;   /* rewind just stays off if NULL */
  game_on_power(retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM));
  LOG("loaded: %ux%u %.4f fps %.0f Hz -> %d Hz, state %zu bytes", av.geometry.base_width,
      av.geometry.base_height, av.timing.fps, e->in_rate, OUT_RATE, e->rw_size);
  return e;
}

void gbc_close(GbcEmu* e) {
  if (!e) return;
  if (e == g_emu) {
    retro_unload_game();
    g_emu = NULL;
  }
  free(e->sram_shadow);
  free(e->rw_pool); free(e->rw_cur); free(e->rw_tmp);
  free(e->rom);
  free(e);
}

void gbc_set_buttons(GbcEmu* e, uint32_t mask) { e->buttons = mask; }

static uint8_t* ram(void) { return retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM); }

static void sync_after_load(GbcEmu* e) { (void)e; game_after_load(ram()); }

/* (a XOR b) packed as [zero run, literal run, literal bytes]..., runs as LEB128. */
static size_t put_n(uint8_t* o, size_t n) { size_t k = 0; do { o[k++] = (uint8_t)((n & 127) | (n > 127 ? 128 : 0)); n >>= 7; } while (n); return k; }
static size_t get_n(const uint8_t* p, size_t* n) { size_t k = 0, v = 0; int sh = 0; do { v |= (size_t)(p[k] & 127) << sh; sh += 7; } while (p[k++] & 128); *n = v; return k; }
static size_t xor_pack(const uint8_t* a, const uint8_t* b, size_t n, uint8_t* out, size_t cap) {
  size_t i = 0, o = 0;
  while (i < n) {
    size_t z = i; while (z < n && a[z] == b[z]) ++z;
    size_t l = z; while (l < n && (a[l] != b[l] || (l + 1 < n && a[l + 1] != b[l + 1]))) ++l;   /* lone equal bytes stay literal */
    if (o + 20 + (l - z) > cap) return 0;
    o += put_n(out + o, z - i); o += put_n(out + o, l - z);
    for (size_t k = z; k < l; ++k) out[o++] = a[k] ^ b[k];
    i = l;
  }
  return o;
}
static void xor_unpack(uint8_t* dst, size_t n, const uint8_t* p, size_t len) {
  size_t i = 0, k = 0, z, l;
  while (k < len && i < n) { k += get_n(p + k, &z); k += get_n(p + k, &l); i += z; for (size_t j = 0; j < l && i < n; ++j) dst[i++] ^= p[k++]; }
}
static void rw_drop_oldest(GbcEmu* e) { if (e->rw_count > 0) e->rw_count--; }
/* Every other frame: the change since the last saved state joins the history. */
static void rw_save(GbcEmu* e) {
  if (!e->rw_pool) return;
  retro_serialize(e->rw_tmp, e->rw_size);
  if (!e->rw_have) { memcpy(e->rw_cur, e->rw_tmp, e->rw_size); e->rw_have = 1; e->rw_count = 0; return; }
  static uint8_t* pack; static size_t pack_cap;
  if (pack_cap < e->rw_size * 2 + 64) { free(pack); pack_cap = e->rw_size * 2 + 64; pack = malloc(pack_cap); if (!pack) { pack_cap = 0; return; } }
  size_t len = xor_pack(e->rw_tmp, e->rw_cur, e->rw_size, pack, pack_cap);
  if (!len || len > RW_POOL / 4) { memcpy(e->rw_cur, e->rw_tmp, e->rw_size); e->rw_count = 0; return; }   /* history cut here */
  if (e->rw_pos + len > RW_POOL) e->rw_pos = 0;   /* wrap */
  /* drop the oldest entries this one would overwrite (or that the ring has no slot for) */
  for (;;) {
    int overlap = 0;
    for (int i = 0; i < e->rw_count && !overlap; ++i) {
      int k = (e->rw_head - 1 - i + RW_SLOTS) % RW_SLOTS;
      overlap = e->rw_pos < e->rw_off[k] + e->rw_len[k] && e->rw_off[k] < e->rw_pos + len;
    }
    if (!overlap && e->rw_count < RW_SLOTS) break;
    rw_drop_oldest(e);
  }
  memcpy(e->rw_pool + e->rw_pos, pack, len);
  e->rw_off[e->rw_head] = e->rw_pos; e->rw_len[e->rw_head] = len;
  e->rw_pos += len;
  e->rw_head = (e->rw_head + 1) % RW_SLOTS;
  e->rw_count++;
  memcpy(e->rw_cur, e->rw_tmp, e->rw_size);
}

/* One rewind step: newest buffered state, rendered silently, then dropped. */
static int rewind_step(GbcEmu* e, uint32_t* argb_out) {
  if (e->rw_have && e->rw_count > 0) {
    /* one step older: the newest change undone */
    e->rw_head = (e->rw_head + RW_SLOTS - 1) % RW_SLOTS;
    e->rw_count--;
    xor_unpack(e->rw_cur, e->rw_size, e->rw_pool + e->rw_off[e->rw_head], e->rw_len[e->rw_head]);
    e->rw_pos = e->rw_off[e->rw_head];   /* that space is free again */
    retro_unserialize(e->rw_cur, e->rw_size);
    sync_after_load(e);
    uint32_t b1 = e->buttons, b2 = e->buttons2;
    e->buttons = e->buttons2 = 0;
    e->pcm_out = NULL; e->pcm_cap = 0; e->pcm_len = 0;
    retro_run();
    e->buttons = b1; e->buttons2 = b2;
    /* the frame just run must not be kept: step back onto the loaded state */
    retro_unserialize(e->rw_cur, e->rw_size);
  }
  if (argb_out) memcpy(argb_out, e->frame, sizeof e->frame);
  return 0;
}

int gbc_run_frame(GbcEmu* e, uint32_t* argb_out, int16_t* pcm_out,
                  int pcm_capacity_frames) {
  e->pcm_out = pcm_out;
  e->pcm_cap = pcm_out ? pcm_capacity_frames : 0;
  e->pcm_len = 0;
  if (e->rewinding) return rewind_step(e, argb_out);
  uint32_t held = e->buttons;
  uint32_t held2 = e->buttons2;
  uint8_t* r = ram();
  game_pre_frame(r, &e->buttons, &e->buttons2);
  /* Turbo: bits 8/9 pulse A/B, 2 frames held, 2 released (15 Hz). A hook that hid a
   * button cleared its turbo bit too, so nothing is pulsed for it. */
  if ((e->turbo_tick++ & 2) == 0) {
    if (e->buttons & GBC_BUTTON_TURBO_A) e->buttons |= GBC_BUTTON_A;
    if (e->buttons & GBC_BUTTON_TURBO_B) e->buttons |= GBC_BUTTON_B;
    if (e->buttons2 & GBC_BUTTON_TURBO_A) e->buttons2 |= GBC_BUTTON_A;
    if (e->buttons2 & GBC_BUTTON_TURBO_B) e->buttons2 |= GBC_BUTTON_B;
  }
  unsigned reads = s9x_joy_reads;
  retro_run();
  game_post_frame(r);
  if (s9x_joy_reads != reads) e->game_frames++;
  e->buttons = held;
  e->buttons2 = held2;
  if ((++e->rw_tick & 1) == 0) rw_save(e);
  if (argb_out) memcpy(argb_out, e->frame, sizeof e->frame);
  e->pcm_out = NULL;
  return e->pcm_len;
}

const uint32_t* gbc_framebuffer(GbcEmu* e) { return e->frame; }

uint64_t gbc_game_frames(GbcEmu* e) { return e->game_frames; }

size_t gbc_sram_size(GbcEmu* e) {
  (void)e;
  return retro_get_memory_data(RETRO_MEMORY_SAVE_RAM)
             ? retro_get_memory_size(RETRO_MEMORY_SAVE_RAM) : 0;
}

int gbc_sram_read(GbcEmu* e, uint8_t* dst, size_t size) {
  if (size != gbc_sram_size(e)) return 0;
  memcpy(dst, retro_get_memory_data(RETRO_MEMORY_SAVE_RAM), size);
  return 1;
}

int gbc_sram_write(GbcEmu* e, const uint8_t* src, size_t size) {
  if (size == 0 || size != gbc_sram_size(e)) return 0;
  memcpy(retro_get_memory_data(RETRO_MEMORY_SAVE_RAM), src, size);
  return 1;
}

int gbc_sram_dirty(GbcEmu* e) {
  size_t n = gbc_sram_size(e);
  if (!n) return 0;
  const uint8_t* cur = retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
  if (e->sram_shadow_size != n) {
    free(e->sram_shadow);
    e->sram_shadow = malloc(n);
    if (!e->sram_shadow) { e->sram_shadow_size = 0; return 0; }
    e->sram_shadow_size = n;
    memcpy(e->sram_shadow, cur, n);
    return 0;
  }
  if (!memcmp(e->sram_shadow, cur, n)) return 0;
  memcpy(e->sram_shadow, cur, n);
  return 1;
}

size_t gbc_state_size(void) { return retro_serialize_size(); }

int gbc_state_save(GbcEmu* e, uint8_t* dst, size_t size) {
  (void)e;
  return retro_serialize(dst, size) ? 1 : 0;
}

int gbc_state_load(GbcEmu* e, const uint8_t* src, size_t size) {
  if (!retro_unserialize(src, size)) return 0;
  sync_after_load(e);
  e->rw_count = 0; e->rw_have = 0;   /* the rewind history belongs to the previous timeline */
  return 1;
}

void core_power_cycle(void) {
  /* Full power cycle (RAM refilled), not the soft reset: nothing of the previous game
   * may survive into the new one. */
  s9x_power();
  if (g_emu) { g_emu->rw_count = 0; g_emu->rw_have = 0; }
  game_on_power(ram());
}

void core_cheats(const char* codes) {
  retro_cheat_reset();
  if (codes && *codes) retro_cheat_set(0, true, codes);
}

void (gbc_reset)(GbcEmu* e) { (void)e; core_power_cycle(); }

int gbc_mod_count(void) { return game_mod_count; }
const GameMod* gbc_mod(int i) { return i >= 0 && i < game_mod_count ? &game_mods[i] : NULL; }
int gbc_mod_get(int i) { const GameMod* m = gbc_mod(i); return m && m->get ? m->get() : 0; }
void gbc_mod_set(int i, int v) { const GameMod* m = gbc_mod(i); if (m && m->set) m->set(v); }
int gbc_mod_find(const char* key) {
  for (int i = 0; i < game_mod_count; ++i) if (!strcmp(game_mods[i].key, key)) return i;
  return -1;
}

void gbc_set_buttons2(GbcEmu* e, uint32_t mask) { e->buttons2 = mask; }

/* No light gun on the SNES side (yet): the Super Scope would go here. */
int gbc_uses_zapper(void) { return 0; }
void gbc_set_pointer(GbcEmu* e, int x, int y, int pressed) { (void)e; (void)x; (void)y; (void)pressed; }

void gbc_set_rewind(GbcEmu* e, int on) { e->rewinding = on && e->rw_pool; }
#ifdef GBC_HOST_TEST
int gbc_rewind_depth(GbcEmu* e, size_t* bytes) { size_t b = 0; for (int i = 0; i < e->rw_count; ++i) b += e->rw_len[(e->rw_head - 1 - i + RW_SLOTS) % RW_SLOTS]; if (bytes) *bytes = b; return e->rw_count; }
#endif

/* Netplay: both phones compare this over the 128 KiB work RAM every few frames; a
 * difference means they drifted apart and the guest asks for the host's state. */
uint32_t gbc_ram_hash(GbcEmu* e) {
  (void)e;
  const uint8_t* r = ram(); uint32_t h = 2166136261u;
  if (r) for (int i = 0; i < WRAM_SIZE; ++i) h = (h ^ r[i]) * 16777619u;
  return h;
}

unsigned gbc_wide_frame(GbcEmu* e, uint32_t* out) {
  if (!e->wide_w) return 0;
  if (out) memcpy(out, e->wide, (size_t)e->wide_w * GBC_SCREEN_HEIGHT * sizeof(uint32_t));
  return e->wide_w;
}
