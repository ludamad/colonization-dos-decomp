/* Authentic Colonization Audio & Music Engine on SDL2 Audio:
 *
 *   1. Parses GSOUND.COL (the 1994 MicroProse General MIDI driver) directly at runtime:
 *        - Extracts all 32 original music tracks (dispatch 0x20..0x3F -> voice stream offsets in DS)
 *        - Extracts the 35-entry COLDIG.BIN digitized SFX table (CS:0x1C7B)
 *   2. Interprets the original MicroProse multi-voice music bytecode:
 *        - Notes (1..0xBA), rests (0x00), chords (0xED/0xEC), program changes (0xF8),
 *          volume/velocity (0xF1/0xF4), pan (0xF2), transpose (0xF7), loops (0xFF/0xFE/0xFD),
 *          subroutines (0xFA/0xF9), jumps (0xFB/0xFC), tempo/dividers (0xBC..0xBF)
 *   3. Synthesizes all voices with a lightweight, warm polyphonic GM synth (flute/fife,
 *      harpsichord/plucked strings, bowed strings, brass/horns, bass, percussion/snare/timpani)
 *      plus mixes real unsigned 8-bit PCM SFX from COLDIG.BIN (19,050 Hz / 11,025 Hz)!
 *
 * Zero copyrighted music/samples are embedded; everything is parsed dynamically from --data-dir.
 */
#include "dos_sdl.h"

#include <SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static int g_audio_sample_rate = 44100;
#define AUDIO_SAMPLE_RATE    g_audio_sample_rate
#define SEQ_TICK_HZ_DEFAULT  55.0
#define MAX_VOICES           8
#define MAX_MIDI_SFX_VOICES  2
#define MAX_NOTES_PER_V      4
#define MAX_SFX_SLOTS        6

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static uint16_t rd_u16(const uint8_t *p) {
  return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t rd_u32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* Human-readable names for the 32 Colonization soundtrack slots (0..31 -> driver 0x20..0x3F) */
static const char *const g_track_names[DOS_AUDIO_MAX_TRACKS] = {
  "00: Colonial March",
  "01: Opening Overture",
  "02: New World Exploration",
  "03: Woodcut Fanfare",
  "04: Settlement Founded",
  "05: Royal Court",
  "06: Discovery",
  "07: Native Encounter",
  "08: Sea Voyage",
  "09: Trade & Prosperity",
  "10: Frontier Waltz",
  "11: Sea Voyage II",
  "12: Harbor Theme",
  "13: Frontier March",
  "14: Pioneer Song",
  "15: Fife & Drum",
  "16: Colonial Reel",
  "17: Village Dance",
  "18: Native Chants",
  "19: Diplomatic Parley",
  "20: Tension on the Frontier",
  "21: Call to Arms",
  "22: Battle Drums",
  "23: Independence Declaration",
  "24: Continental Congress",
  "25: Revolutionary March",
  "26: Royal Expeditionary Force",
  "27: Siege & Valor",
  "28: Treaty of Peace",
  "29: Victory Celebration",
  "30: Lament / Defeat",
  "31: Grand Finale"
};

typedef struct {
  int voice_count;
  uint16_t voice_offsets[MAX_VOICES];
} TrackDef;

typedef struct {
  uint32_t offset;
  uint32_t length;
  uint32_t rate_hz;
} DigSfxDef;

typedef struct {
  int active;
  int releasing;
  int note;
  double phase;
  double phase_inc;
  double env;
  double age;
  double release_rate;
  float  decay_mul;
} SynthNote;

#define SIN_LUT_BITS 12
#define SIN_LUT_SIZE (1 << SIN_LUT_BITS)
#define SIN_LUT_MASK (SIN_LUT_SIZE - 1)
static float g_sin_lut[SIN_LUT_SIZE];
static int   g_sin_lut_ready = 0;

static void init_sin_lut(void) {
  int i;
  if (g_sin_lut_ready) return;
  for (i = 0; i < SIN_LUT_SIZE; ++i) {
    g_sin_lut[i] = (float)sin((2.0 * M_PI * (double)i) / (double)SIN_LUT_SIZE);
  }
  g_sin_lut_ready = 1;
}

static inline float fast_soft_clip(float x) {
  if (x > 3.0f) return 1.0f;
  if (x < -3.0f) return -1.0f;
  {
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
  }
}

typedef struct {
  int active;
  uint16_t pc;
  uint16_t start_pc;
  uint16_t loop_inner_pc;
  int loop_inner_cnt;
  uint16_t loop_outer_pc;
  int loop_outer_cnt;
  uint16_t call_stack[8];
  int call_sp;
  int wait_ticks;
  int total_ticks;
  int program;          /* GM program 0..127 */
  int velocity;         /* 0..127 */
  int volume;           /* 0..127 */
  int pan;              /* 0..127 */
  int8_t detune_cents;  /* 0xF7 subtle fine-detune (NOT whole semitones) */
  int is_perc;
  SynthNote notes[MAX_NOTES_PER_V];
} SeqVoice;

typedef struct {
  int active;
  const uint8_t *samples;
  uint32_t length;
  double pos;
  double step;
} ActiveSfx;

static SDL_AudioDeviceID g_audio_dev = 0;
static int g_audio_headless = 0;
static int g_muted = 0;

static uint8_t *g_gsound_ds = NULL;
static size_t   g_gsound_ds_size = 0;
static TrackDef g_tracks[DOS_AUDIO_MAX_TRACKS];
static int      g_track_count = 0;
static int      g_current_track = -1;

static uint8_t  *g_coldig = NULL;
static size_t    g_coldig_size = 0;
static DigSfxDef g_sfx[DOS_AUDIO_MAX_SFX];
static int       g_sfx_count = 0;

/* GSOUND.COL command 0x40..0x5C -> COLDIG.BIN sample index (or -1 if MIDI-only),
 * plus MIDI-only SFX voice streams (e.g. 0x46/0x47 UI clicks, 0x59 timpani),
 * parsed directly from the 1994 driver jump table at CS:0x2AC4. */
#define DOS_AUDIO_MAX_SFX_CMDS 35
static int      g_sfx_cmd_to_dig[DOS_AUDIO_MAX_SFX_CMDS];
static TrackDef g_sfx_cmd_midi[DOS_AUDIO_MAX_SFX_CMDS];
static int      g_sfx_cmd_count = 0;
/* GSOUND.COL one-shot MIDI fanfares 0x8020..0x8026 from jump table at CS:0x2AB6 */
#define DOS_AUDIO_MAX_FANFARES 8
static TrackDef g_fanfares[DOS_AUDIO_MAX_FANFARES];
static int      g_fanfare_count = 0;

static SeqVoice  g_voices[MAX_VOICES];
static SeqVoice  g_midi_sfx_voices[MAX_MIDI_SFX_VOICES];
static ActiveSfx g_active_sfx[MAX_SFX_SLOTS];
static double    g_tick_accum = 0.0;
static double    g_seq_tick_hz = SEQ_TICK_HZ_DEFAULT;
static double    g_music_fade = 1.0;
static int       g_music_fading = 0;
static uint32_t  g_noise_rng = 0x12345678u;

/* Parse GSOUND.COL MZ executable to extract all 32 music voice tables and 35 COLDIG.BIN entries */
static int parse_gsound(const char *data_dir) {
  size_t sz = 0;
  uint8_t *raw = dos_read_file_ci(data_dir, "GSOUND.COL", &sz);
  uint16_t cparhdr, max_sfx;
  size_t hdr_sz, img_sz, ds_off = 0x3220;
  const uint8_t *img;
  int i;

  if (!raw) return -1;
  if (sz < 0x3500 || raw[0] != 'M' || raw[1] != 'Z') {
    free(raw);
    return -1;
  }
  cparhdr = rd_u16(raw + 8);
  hdr_sz = (size_t)cparhdr * 16u;
  if (hdr_sz + 0x3400 > sz) {
    free(raw);
    return -1;
  }
  img = raw + hdr_sz;
  img_sz = sz - hdr_sz;

  /* Locate DS segment from MZ relocation table entry 1 (offset 0x002A in image) */
  if (img_sz > 0x002C) {
    uint16_t ds_seg = rd_u16(img + 0x002A);
    if (ds_seg > 0 && (size_t)ds_seg * 16u < img_sz) {
      ds_off = (size_t)ds_seg * 16u;
    }
  }

  g_gsound_ds_size = img_sz - ds_off;
  g_gsound_ds = (uint8_t *)malloc(g_gsound_ds_size);
  if (!g_gsound_ds) {
    free(raw);
    return -1;
  }
  memcpy(g_gsound_ds, img + ds_off, g_gsound_ds_size);

  /* Extract the 32 music track handlers from dispatch table at CS:0x2A6E (IDs 0x20..[CS:0x331A]) */
  max_sfx = rd_u16(img + 0x331A);
  if (max_sfx >= 0x20 && max_sfx < 0x40) {
    int n_tracks = (int)(max_sfx - 0x20 + 1);
    if (n_tracks > DOS_AUDIO_MAX_TRACKS) n_tracks = DOS_AUDIO_MAX_TRACKS;
    g_track_count = n_tracks;
    for (i = 0; i < n_tracks; ++i) {
      uint16_t fn_off = rd_u16(img + 0x2A6E + i * 2);
      size_t p = fn_off;
      int vc = 0;
      memset(&g_tracks[i], 0, sizeof(g_tracks[i]));
      /* Scan the short handler stub for `mov cx, imm16` (0xB9 lo hi) before `ret` (0xC3) */
      while (p + 3 < ds_off && p < (size_t)fn_off + 96) {
        uint8_t op = img[p];
        if (op == 0xC3) break;
        if (op == 0xB9) {
          uint16_t stream_off = rd_u16(img + p + 1);
          if (stream_off < g_gsound_ds_size && vc < MAX_VOICES) {
            g_tracks[i].voice_offsets[vc++] = stream_off;
          }
          p += 3;
        } else if (op == 0xE8 || op == 0xE9) {
          p += 3;
        } else if (op == 0xC6 && p + 5 < ds_off && img[p + 1] == 0x06) {
          p += 5;
        } else {
          ++p;
        }
      }
      g_tracks[i].voice_count = vc;
    }
  }

  /* Extract the 35 COLDIG.BIN sample descriptors at CS:0x1C7B.
   * Per GSOUND.COL CS:0x27ED (`cmp bx, 5`), entries 0..4 play at 19,050 Hz (0x4A6A)
   * and entries 5..34 play at 11,025 Hz (0x2B11). */
  g_coldig = dos_read_file_ci(data_dir, "COLDIG.BIN", &g_coldig_size);
  if (g_coldig && g_coldig_size > 0 && 0x1C7B + DOS_AUDIO_MAX_SFX * 8 <= ds_off) {
    g_sfx_count = 0;
    for (i = 0; i < DOS_AUDIO_MAX_SFX; ++i) {
      uint32_t off = rd_u32(img + 0x1C7B + i * 8);
      uint32_t len = rd_u32(img + 0x1C7B + i * 8 + 4);
      if (len == 0 || off + len > g_coldig_size) break;
      g_sfx[g_sfx_count].offset = off;
      g_sfx[g_sfx_count].length = len;
      g_sfx[g_sfx_count].rate_hz = (i < 5) ? 19050u : 11025u;
      ++g_sfx_count;
    }
  }

  /* Extract GSOUND.COL SFX command dispatch map (0x40..[CS:0x331C]) from table at CS:0x2AC4.
   * Each handler starts with `mov ax, imm16; call 0x30C4` (0xB8 lo hi 0xE8 ...) for digitized
   * COLDIG.BIN playback, or `mov cx, imm16; ...` (0xB9) for MIDI-only SFX (0x46, 0x47, 0x59). */
  g_sfx_cmd_count = 0;
  for (i = 0; i < DOS_AUDIO_MAX_SFX_CMDS; ++i) {
    g_sfx_cmd_to_dig[i] = -1;
    memset(&g_sfx_cmd_midi[i], 0, sizeof(g_sfx_cmd_midi[i]));
  }
  {
    uint16_t max_cmd = rd_u16(img + 0x331C);
    if (max_cmd >= 0x40 && max_cmd < 0x40 + DOS_AUDIO_MAX_SFX_CMDS) {
      int n_cmds = (int)(max_cmd - 0x40 + 1);
      g_sfx_cmd_count = n_cmds;
      for (i = 0; i < n_cmds; ++i) {
        uint16_t fn_off = rd_u16(img + 0x2AC4 + i * 2);
        if ((size_t)fn_off + 6 <= ds_off && img[fn_off] == 0xB8 && img[fn_off + 3] == 0xE8) {
          uint16_t dig_idx = rd_u16(img + fn_off + 1);
          if (dig_idx < (uint16_t)g_sfx_count) {
            g_sfx_cmd_to_dig[i] = (int)dig_idx;
          }
        } else {
          /* MIDI-only SFX stub: collect `mov cx, imm16` (0xB9) stream offsets up to `jmp`/`ret`. */
          size_t p = fn_off;
          int vc = 0;
          while (p + 3 < ds_off && p < (size_t)fn_off + 32 && vc < MAX_MIDI_SFX_VOICES) {
            uint8_t op = img[p];
            if (op == 0xC3) break;
            if (op == 0xB9) {
              uint16_t stream_off = rd_u16(img + p + 1);
              if (stream_off < g_gsound_ds_size) {
                g_sfx_cmd_midi[i].voice_offsets[vc++] = stream_off;
              }
              p += 3;
            } else if (op == 0xE9) {
              /* Tail-jump terminates this SFX stub */
              break;
            } else if (op == 0xE8) {
              p += 3;
            } else {
              ++p;
            }
          }
          g_sfx_cmd_midi[i].voice_count = vc;
        }
      }
    }
  }

  /* Extract one-shot MIDI fanfare handlers (0x8020..[CS:0x331E]) from table at CS:0x2AB6. */
  g_fanfare_count = 0;
  {
    uint16_t max_ff = rd_u16(img + 0x331E);
    if (max_ff >= 0x8020 && max_ff < 0x8020 + DOS_AUDIO_MAX_FANFARES) {
      int n_ff = (int)(max_ff - 0x8020 + 1);
      g_fanfare_count = n_ff;
      for (i = 0; i < n_ff; ++i) {
        uint16_t fn_off = rd_u16(img + 0x2AB6 + i * 2);
        size_t p = fn_off;
        int vc = 0;
        memset(&g_fanfares[i], 0, sizeof(g_fanfares[i]));
        while (p + 3 < ds_off && p < (size_t)fn_off + 64) {
          uint8_t op = img[p];
          if (op == 0xC3) break;
          if (op == 0xB9) {
            uint16_t stream_off = rd_u16(img + p + 1);
            if (stream_off < g_gsound_ds_size && vc < MAX_VOICES) {
              g_fanfares[i].voice_offsets[vc++] = stream_off;
            }
            p += 3;
          } else if (op == 0xE8 || op == 0xE9) {
            p += 3;
          } else {
            ++p;
          }
        }
        g_fanfares[i].voice_count = vc;
      }
    }
  }

  free(raw);
  return 0;
}

static void voice_clear_notes(SeqVoice *v) {
  int i;
  for (i = 0; i < MAX_NOTES_PER_V; ++i) {
    if (v->notes[i].active) {
      /* Smooth 5ms anti-click release ramp instead of instant hard-cut */
      v->notes[i].releasing = 1;
    }
  }
}

static void voice_trigger_note(SeqVoice *v, int slot, int midi_note) {
  SynthNote *n;
  double freq;
  if (slot < 0 || slot >= MAX_NOTES_PER_V) return;
  n = &v->notes[slot];
  if (midi_note <= 0 || midi_note > 127 || (!v->is_perc && (midi_note < 24 || midi_note > 108))) {
    if (n->active) n->releasing = 1;
    return;
  }
  /* Authentic MIDI note to frequency: A4 (69) = 440 Hz, plus subtle 0xF7 chorus detune */
  freq = 440.0 * pow(2.0, (((double)midi_note - 69.0) + (double)v->detune_cents / 100.0) / 12.0);
  n->active = 1;
  n->releasing = 0;
  n->note = midi_note;
  n->phase = 0.0;
  n->phase_inc = freq / (double)AUDIO_SAMPLE_RATE;
  n->env = 1.0;
  n->age = 0.0;
  n->decay_mul = 0.0f;
  /* Plucked/percussive programs decay faster than sustained wind/strings */
  if (v->is_perc) {
    n->release_rate = 14.0;
  } else if (v->program <= 31) {
    n->release_rate = 3.2; /* Piano / harpsichord / guitar */
  } else if (v->program >= 40 && v->program <= 79) {
    n->release_rate = 0.9; /* Strings / brass / fife / flute */
  } else {
    n->release_rate = 2.0;
  }
}

static uint8_t ds_byte(uint16_t off) {
  if (!g_gsound_ds || off >= g_gsound_ds_size) return 0;
  return g_gsound_ds[off];
}

static uint16_t ds_word(uint16_t off) {
  if (!g_gsound_ds || (size_t)off + 1 >= g_gsound_ds_size) return 0;
  return rd_u16(g_gsound_ds + off);
}

static void step_voice(SeqVoice *v) {
  int safety = 0;
  if (!v->active || !g_gsound_ds) return;
  if (++v->total_ticks > 13200) {
    /* Cap any runaway looping voice at ~4 min so select_music_for_state() advances cleanly */
    v->active = 0;
    voice_clear_notes(v);
    return;
  }
  if (v->wait_ticks > 1) {
    --v->wait_ticks;
    return;
  }

  while (v->active && safety++ < 64) {
    uint8_t op;
    if (v->pc >= g_gsound_ds_size) {
      v->active = 0;
      voice_clear_notes(v);
      return;
    }
    op = ds_byte(v->pc);

    /* Note or Rest (0x00..0x7F valid MIDI notes/rests; 0x80..0xBA skip cleanly without cutting sound) */
    if ((op & 0x80u) == 0u) {
      uint8_t dur = ds_byte((uint16_t)(v->pc + 1));
      v->pc = (uint16_t)(v->pc + 2);
      if (op == 0 && dur == 0) {
        /* End of voice stream: stop this voice so GSOUND.COL cmd 8 reports track finished
         * once all voices complete, allowing Colonization's select_music_for_state()
         * to advance to the next song in the era pool (just like 1994 GSOUND.COL). */
        v->active = 0;
        voice_clear_notes(v);
        return;
      }
      if (op == 0) {
        voice_clear_notes(v);
        v->wait_ticks = dur ? dur : 1;
        return;
      }
      voice_clear_notes(v);
      voice_trigger_note(v, 0, (int)op);
      v->wait_ticks = dur ? dur : 1;
      return;
    }
    if (op <= 0xBAu) {
      v->pc = (uint16_t)(v->pc + 2);
      continue;
    }

    /* Control opcodes (0xBB..0xFF) */
    switch (op) {
      case 0xFF: { /* Inner loop */
        uint8_t cnt = ds_byte((uint16_t)(v->pc + 1));
        if (v->loop_inner_cnt == 0) {
          if (cnt == 0) {
            v->pc = (uint16_t)(v->pc + 2);
            v->loop_inner_pc = v->pc;
          } else {
            v->loop_inner_cnt = (int)cnt;
            v->pc = v->loop_inner_pc;
          }
        } else {
          --v->loop_inner_cnt;
          if (v->loop_inner_cnt == 0) {
            v->pc = (uint16_t)(v->pc + 2);
          } else {
            v->pc = v->loop_inner_pc;
          }
        }
        break;
      }
      case 0xFE: { /* Outer loop */
        uint8_t cnt = ds_byte((uint16_t)(v->pc + 1));
        if (v->loop_outer_cnt == 0) {
          if (cnt == 0) {
            v->pc = (uint16_t)(v->pc + 2);
            v->loop_outer_pc = v->pc;
            v->loop_inner_pc = v->pc;
          } else {
            v->loop_outer_cnt = (int)cnt;
            v->pc = v->loop_outer_pc;
          }
        } else {
          --v->loop_outer_cnt;
          if (v->loop_outer_cnt == 0) {
            v->pc = (uint16_t)(v->pc + 2);
          } else {
            v->pc = v->loop_outer_pc;
          }
        }
        break;
      }
      case 0xFD: /* Restart from start_pc */
        v->pc = v->start_pc;
        break;
      case 0xFC: { /* Jump & set start_pc */
        uint16_t dst = ds_word((uint16_t)(v->pc + 1));
        v->start_pc = dst;
        v->loop_inner_pc = dst;
        v->pc = dst;
        break;
      }
      case 0xFB: /* Jump */
        v->pc = ds_word((uint16_t)(v->pc + 1));
        break;
      case 0xFA: { /* Call subroutine */
        uint16_t dst = ds_word((uint16_t)(v->pc + 1));
        if (v->call_sp < 8) {
          v->call_stack[v->call_sp++] = (uint16_t)(v->pc + 3);
        }
        v->pc = dst;
        break;
      }
      case 0xF9: /* Return from subroutine */
        if (v->call_sp > 0) {
          v->pc = v->call_stack[--v->call_sp];
        } else {
          v->pc = (uint16_t)(v->pc + 1);
        }
        break;
      case 0xF8: /* GM Program Change */
        v->program = (int)(ds_byte((uint16_t)(v->pc + 1)) & 0x7Fu);
        v->pc = (uint16_t)(v->pc + 2);
        break;
      case 0xF7: { /* Fine chorus detune (NOT whole-semitone transpose!) */
        int8_t d = (int8_t)ds_byte((uint16_t)(v->pc + 1));
        if (d > 12) d = 12;
        if (d < -12) d = -12;
        v->detune_cents = d;
        v->pc = (uint16_t)(v->pc + 2);
        break;
      }
      case 0xF6:
      case 0xF5:
        v->pc = (uint16_t)(v->pc + 4);
        break;
      case 0xF4: /* Velocity */
        v->velocity = (int)(ds_byte((uint16_t)(v->pc + 1)) & 0x7Fu);
        v->pc = (uint16_t)(v->pc + 2);
        break;
      case 0xF3:
        v->pc = (uint16_t)(v->pc + 3);
        break;
      case 0xF2: /* Pan (legacy alias) */
        v->pan = (int)(ds_byte((uint16_t)(v->pc + 1)) & 0x7Fu);
        v->pc = (uint16_t)(v->pc + 2);
        break;
      case 0xF1: /* Channel Volume */
        v->volume = (int)(ds_byte((uint16_t)(v->pc + 1)) & 0x7Fu);
        v->pc = (uint16_t)(v->pc + 2);
        break;
      case 0xF0: /* Stereo Pan (0=left, 64=center, 127=right) */
        v->pan = (int)(ds_byte((uint16_t)(v->pc + 1)) & 0x7Fu);
        v->pc = (uint16_t)(v->pc + 2);
        break;
      case 0xEF:
      case 0xEE:
        v->pc = (uint16_t)(v->pc + 2);
        break;
      case 0xED:
      case 0xEC: { /* Chord / Drum hit: op <n> <note0..noteN-1> <dur> */
        int n = (int)ds_byte((uint16_t)(v->pc + 1));
        int k;
        uint8_t dur;
        if (n < 1) n = 1;
        if (n > 8) n = 8;
        voice_clear_notes(v);
        for (k = 0; k < n && k < MAX_NOTES_PER_V; ++k) {
          uint8_t note = ds_byte((uint16_t)(v->pc + 2 + k));
          voice_trigger_note(v, k, (int)note);
        }
        dur = ds_byte((uint16_t)(v->pc + 2 + n));
        v->pc = (uint16_t)(v->pc + 3 + n);
        v->wait_ticks = dur ? dur : 1;
        return;
      }
      case 0xEB:
      case 0xEA:
        v->pc = (uint16_t)(v->pc + 4);
        break;
      case 0xE9: /* Conditional / 3-byte */
        v->pc = (uint16_t)(v->pc + 3);
        break;
      case 0xD4: /* 5-byte conditional jump */
        v->pc = (uint16_t)(v->pc + 5);
        break;
      case 0xBF: { /* Song tempo divider (typical 5..12, nominal 9 => ~55 Hz) */
        uint8_t tdiv = ds_byte((uint16_t)(v->pc + 1));
        if (tdiv >= 3u && tdiv <= 20u) {
          double hz = 55.0 * (9.0 / (double)tdiv);
          if (hz < 32.0) hz = 32.0;
          if (hz > 95.0) hz = 95.0;
          g_seq_tick_hz = hz;
        }
        v->pc = (uint16_t)(v->pc + 2);
        break;
      }
      case 0xBE: /* 3-byte tempo divider */
        v->pc = (uint16_t)(v->pc + 3);
        break;
      default:
        /* 2-byte parameter opcodes (0xBB..0xE8) */
        v->pc = (uint16_t)(v->pc + 2);
        break;
    }
  }
  /* Hit safety iteration cap (e.g. tight 0-duration loop): stop voice cleanly */
  v->active = 0;
  voice_clear_notes(v);
}

static float synth_voice_sample(SeqVoice *v) {
  float sum = 0.0f;
  int i;
  float gain;
  int has_any = 0;
  for (i = 0; i < MAX_NOTES_PER_V; ++i) {
    if (v->notes[i].active) { has_any = 1; break; }
  }
  if (!has_any) return 0.0f;

  gain = ((float)v->volume / 127.0f) * ((float)v->velocity / 127.0f);
  if (gain < 0.05f) gain = 0.35f;

  for (i = 0; i < MAX_NOTES_PER_V; ++i) {
    SynthNote *n = &v->notes[i];
    float s = 0.0f;
    float attack;
    if (!n->active) continue;

    n->age += 1.0 / (double)AUDIO_SAMPLE_RATE;
    attack = (n->age < 0.008) ? (float)(n->age / 0.008) : 1.0f;
    if (n->releasing) {
      n->env -= 1.0 / (0.005 * (double)AUDIO_SAMPLE_RATE);
      if (n->env <= 0.001) {
        n->env = 0.0;
        n->active = 0;
        n->releasing = 0;
        continue;
      }
    } else {
      if (n->decay_mul <= 0.0f) {
        n->decay_mul = (float)exp(-n->release_rate / (double)AUDIO_SAMPLE_RATE);
      }
      n->env *= (double)n->decay_mul;
      if (n->env <= 0.0005) {
        n->env = 0.0;
        n->active = 0;
        continue;
      }
    }

    if (v->is_perc) {
      g_noise_rng = g_noise_rng * 1664525u + 1013904223u;
      float nz = ((float)((int32_t)(g_noise_rng >> 16) - 32768) / 32768.0f);
      int idx = ((int)(n->phase * (double)SIN_LUT_SIZE)) & SIN_LUT_MASK;
      float body = g_sin_lut[idx];
      s = (n->note <= 37) ? (body * 0.8f + nz * 0.2f) : (nz * 0.65f + body * 0.35f);
      n->phase += (n->note <= 37 ? 85.0 : 180.0) / (double)AUDIO_SAMPLE_RATE;
      if (n->phase >= 1.0) n->phase -= 1.0;
    } else {
      float ph = (float)n->phase;
      int idx = ((int)(ph * (float)SIN_LUT_SIZE)) & SIN_LUT_MASK;
      if (v->program >= 72 && v->program <= 79) {
        s = 0.78f * g_sin_lut[idx]
          + 0.18f * g_sin_lut[(idx * 2) & SIN_LUT_MASK]
          + 0.04f * g_sin_lut[(idx * 3) & SIN_LUT_MASK];
      } else if (v->program >= 56 && v->program <= 63) {
        s = 0.55f * g_sin_lut[idx]
          + 0.28f * g_sin_lut[(idx * 2) & SIN_LUT_MASK]
          + 0.14f * g_sin_lut[(idx * 3) & SIN_LUT_MASK]
          + 0.06f * g_sin_lut[(idx * 4) & SIN_LUT_MASK];
      } else if (v->program <= 15) {
        float tri = 4.0f * (ph < 0.5f ? ph : (1.0f - ph)) - 1.0f;
        s = 0.6f * tri
          + 0.3f * g_sin_lut[(idx * 2) & SIN_LUT_MASK]
          + 0.1f * g_sin_lut[(idx * 3) & SIN_LUT_MASK];
      } else {
        float saw = 2.0f * (ph >= 0.5f ? (ph - 1.0f) : ph);
        s = 0.55f * g_sin_lut[idx]
          + 0.30f * saw
          + 0.15f * g_sin_lut[(idx * 2) & SIN_LUT_MASK];
      }
      n->phase += n->phase_inc;
      if (n->phase >= 1.0) n->phase -= 1.0;
    }

    sum += s * attack * (float)n->env * gain;
  }
  return sum;
}

void dos_audio_render_samples(int16_t *stereo_out, int frame_count) {
  int f, v, s;
  double samples_per_tick;
  if (g_muted) {
    memset(stereo_out, 0, (size_t)frame_count * 2u * sizeof(int16_t));
    return;
  }
  init_sin_lut();
  samples_per_tick = (double)AUDIO_SAMPLE_RATE / g_seq_tick_hz;

  for (f = 0; f < frame_count; ++f) {
    float mix_l = 0.0f;
    float mix_r = 0.0f;

    g_tick_accum += 1.0;
    if (g_tick_accum >= samples_per_tick) {
      g_tick_accum -= samples_per_tick;
      for (v = 0; v < MAX_VOICES; ++v) {
        step_voice(&g_voices[v]);
      }
      for (v = 0; v < MAX_MIDI_SFX_VOICES; ++v) {
        step_voice(&g_midi_sfx_voices[v]);
      }
      samples_per_tick = (double)AUDIO_SAMPLE_RATE / g_seq_tick_hz;
    }

    if (g_music_fading) {
      g_music_fade -= 1.0 / (0.025 * (double)AUDIO_SAMPLE_RATE);
      if (g_music_fade <= 0.0) {
        g_music_fade = 0.0;
        g_music_fading = 0;
        memset(g_voices, 0, sizeof(g_voices));
        g_current_track = -1;
      }
    }

    if (g_muted) {
      stereo_out[f * 2 + 0] = 0;
      stereo_out[f * 2 + 1] = 0;
      continue;
    }

    for (v = 0; v < MAX_VOICES; ++v) {
      float sample = synth_voice_sample(&g_voices[v]) * 0.22f * (float)g_music_fade;
      if (sample != 0.0f) {
        float pan = (float)g_voices[v].pan / 127.0f;
        mix_l += sample * (1.15f - 0.3f * pan);
        mix_r += sample * (0.85f + 0.3f * pan);
      }
    }
    for (v = 0; v < MAX_MIDI_SFX_VOICES; ++v) {
      float sample = synth_voice_sample(&g_midi_sfx_voices[v]) * 0.32f;
      mix_l += sample;
      mix_r += sample;
    }
    for (s = 0; s < MAX_SFX_SLOTS; ++s) {
      ActiveSfx *fx = &g_active_sfx[s];
      uint32_t idx;
      float frac, s0, s1, pcm, edge;
      if (!fx->active) continue;
      idx = (uint32_t)fx->pos;
      if (idx >= fx->length) {
        fx->active = 0;
        continue;
      }
      frac = (float)(fx->pos - (double)idx);
      s0 = ((float)fx->samples[idx] - 128.0f) * (1.0f / 128.0f);
      s1 = (idx + 1u < fx->length) ? (((float)fx->samples[idx + 1u] - 128.0f) * (1.0f / 128.0f)) : 0.0f;
      edge = 1.0f;
      if (fx->pos < 24.0) edge = (float)(fx->pos / 24.0);
      else if ((double)fx->length - fx->pos < 24.0) edge = (float)(((double)fx->length - fx->pos) / 24.0);
      if (edge < 0.0f) edge = 0.0f;
      pcm = (s0 + (s1 - s0) * frac) * edge * 0.65f;
      mix_l += pcm;
      mix_r += pcm;
      fx->pos += fx->step;
    }

    mix_l = fast_soft_clip(mix_l);
    mix_r = fast_soft_clip(mix_r);
    stereo_out[f * 2 + 0] = (int16_t)(mix_l * 30000.0f);
    stereo_out[f * 2 + 1] = (int16_t)(mix_r * 30000.0f);
  }
}

static void sdl_audio_callback(void *userdata, Uint8 *stream, int len) {
  (void)userdata;
  dos_audio_render_samples((int16_t *)(void *)stream, len / 4);
}

int dos_audio_init(const char *data_dir, int headless) {
  SDL_AudioSpec want, have;
  g_audio_headless = headless;
  memset(g_voices, 0, sizeof(g_voices));
  memset(g_midi_sfx_voices, 0, sizeof(g_midi_sfx_voices));
  memset(g_active_sfx, 0, sizeof(g_active_sfx));

  if (data_dir && data_dir[0]) {
    parse_gsound(data_dir);
  }

  if (headless) return 0;

  if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
    fprintf(stderr, "dos_audio: SDL audio unavailable (%s); continuing muted.\n", SDL_GetError());
    return 0;
  }

  SDL_zero(want);
  want.freq = 44100;
  want.format = AUDIO_S16SYS;
  want.channels = 2;
  want.callback = sdl_audio_callback;
#ifdef __EMSCRIPTEN__
  want.samples = 8192; /* ~170ms WebAudio buffer prevents main-thread Asyncify/GC underruns */
  g_audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
#else
  want.samples = 1024;
  g_audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
#endif
  if (g_audio_dev != 0) {
    if (have.freq >= 11025 && have.freq <= 96000) {
      g_audio_sample_rate = have.freq;
    }
    SDL_PauseAudioDevice(g_audio_dev, 0);
  }
  return 0;
}

void dos_audio_shutdown(void) {
  if (g_audio_dev != 0) {
    SDL_CloseAudioDevice(g_audio_dev);
    g_audio_dev = 0;
  }
  free(g_gsound_ds);
  g_gsound_ds = NULL;
  g_gsound_ds_size = 0;
  free(g_coldig);
  g_coldig = NULL;
  g_coldig_size = 0;
}

void dos_audio_play_music(int track_idx) {
  int i;
  if (g_track_count <= 0) return;
  if (track_idx < 0 || track_idx >= g_track_count) {
    track_idx = ((track_idx % g_track_count) + g_track_count) % g_track_count;
  }
  if (g_audio_dev) SDL_LockAudioDevice(g_audio_dev);
  memset(g_voices, 0, sizeof(g_voices));
  g_current_track = track_idx;
  g_tick_accum = 0.0;
  g_seq_tick_hz = SEQ_TICK_HZ_DEFAULT;
  g_music_fade = 1.0;
  g_music_fading = 0;
  for (i = 0; i < g_tracks[track_idx].voice_count && i < MAX_VOICES; ++i) {
    uint16_t off = g_tracks[track_idx].voice_offsets[i];
    SeqVoice *v = &g_voices[i];
    v->active = 1;
    v->pc = off;
    v->start_pc = off;
    v->loop_inner_pc = off;
    v->loop_outer_pc = off;
    v->wait_ticks = 1;
    v->program = (i == 0) ? 72 : ((i == 1) ? 48 : 6);
    v->velocity = 96;
    v->volume = 96;
    v->pan = 64 + ((i & 1) ? 18 : -18);
    /* Last voice in 5+ voice marches is often percussion (uses 0xED 0x02 0x26 0x28 drum pattern) */
    v->is_perc = (i == g_tracks[track_idx].voice_count - 1 && g_tracks[track_idx].voice_count >= 4 &&
                  off + 11 < g_gsound_ds_size &&
                  (ds_byte(off) == 0xBB || ds_byte((uint16_t)(off + 11)) == 0xED));
  }
  if (g_audio_dev) SDL_UnlockAudioDevice(g_audio_dev);
}

void dos_audio_stop_music(void) {
  if (g_audio_dev) SDL_LockAudioDevice(g_audio_dev);
  if (g_current_track >= 0 && !g_audio_headless && g_audio_dev != 0) {
    /* Smooth 25ms fade-out instead of hard cut pop */
    g_music_fading = 1;
  } else {
    memset(g_voices, 0, sizeof(g_voices));
    g_current_track = -1;
    g_music_fading = 0;
    g_music_fade = 1.0;
  }
  if (g_audio_dev) SDL_UnlockAudioDevice(g_audio_dev);
}

int dos_audio_is_music_playing(void) {
  int i;
  int playing = 0;
  if (g_audio_dev) SDL_LockAudioDevice(g_audio_dev);
  if (g_current_track >= 0) {
    if (g_audio_headless || g_audio_dev == 0) {
      playing = 1;
    } else {
      for (i = 0; i < MAX_VOICES; ++i) {
        if (g_voices[i].active) {
          playing = 1;
          break;
        }
      }
      if (!playing) g_current_track = -1;
    }
  }
  if (g_audio_dev) SDL_UnlockAudioDevice(g_audio_dev);
  return playing;
}

void dos_audio_play_sfx(int sfx_idx) {
  int i;
  if (!g_coldig || g_sfx_count <= 0) return;
  if (sfx_idx < 0 || sfx_idx >= g_sfx_count) return;
  if (g_audio_dev) SDL_LockAudioDevice(g_audio_dev);
  for (i = 0; i < MAX_SFX_SLOTS; ++i) {
    if (!g_active_sfx[i].active) break;
  }
  if (i == MAX_SFX_SLOTS) i = 0;
  g_active_sfx[i].active = 1;
  g_active_sfx[i].samples = g_coldig + g_sfx[sfx_idx].offset;
  g_active_sfx[i].length = g_sfx[sfx_idx].length;
  g_active_sfx[i].pos = 0.0;
  g_active_sfx[i].step = (double)g_sfx[sfx_idx].rate_hz / (double)AUDIO_SAMPLE_RATE;
  if (g_audio_dev) SDL_UnlockAudioDevice(g_audio_dev);
}

void dos_audio_play_sfx_cmd(uint16_t cmd) {
  if (cmd >= 0x8020u && cmd < 0x8020u + (uint16_t)g_fanfare_count) {
    const TrackDef *ff = &g_fanfares[cmd - 0x8020u];
    int i;
    if (ff->voice_count <= 0) return;
    if (g_audio_dev) SDL_LockAudioDevice(g_audio_dev);
    memset(g_voices, 0, sizeof(g_voices));
    g_current_track = 31; /* active until one-shot fanfare finishes */
    g_tick_accum = 0.0;
    g_seq_tick_hz = SEQ_TICK_HZ_DEFAULT;
    g_music_fade = 1.0;
    g_music_fading = 0;
    for (i = 0; i < ff->voice_count && i < MAX_VOICES; ++i) {
      uint16_t off = ff->voice_offsets[i];
      SeqVoice *v = &g_voices[i];
      v->active = 1;
      v->pc = off;
      v->start_pc = off;
      v->loop_inner_pc = off;
      v->loop_outer_pc = off;
      v->wait_ticks = 1;
      v->program = (i == 0) ? 56 : 48;
      v->velocity = 104;
      v->volume = 100;
      v->pan = 64;
    }
    if (g_audio_dev) SDL_UnlockAudioDevice(g_audio_dev);
    return;
  }
  if (cmd >= 0x40u && cmd < 0x40u + (uint16_t)g_sfx_cmd_count) {
    int idx = (int)(cmd - 0x40u);
    int dig = g_sfx_cmd_to_dig[idx];
    if (dig >= 0) {
      dos_audio_play_sfx(dig);
    } else if (g_sfx_cmd_midi[idx].voice_count > 0) {
      int i;
      if (g_audio_dev) SDL_LockAudioDevice(g_audio_dev);
      memset(g_midi_sfx_voices, 0, sizeof(g_midi_sfx_voices));
      for (i = 0; i < g_sfx_cmd_midi[idx].voice_count && i < MAX_MIDI_SFX_VOICES; ++i) {
        uint16_t off = g_sfx_cmd_midi[idx].voice_offsets[i];
        SeqVoice *v = &g_midi_sfx_voices[i];
        v->active = 1;
        v->pc = off;
        v->start_pc = off;
        v->loop_inner_pc = off;
        v->loop_outer_pc = off;
        v->wait_ticks = 1;
        v->program = 47; /* Timpani / default MIDI SFX */
        v->velocity = 112;
        v->volume = 112;
        v->pan = 64;
      }
      if (g_audio_dev) SDL_UnlockAudioDevice(g_audio_dev);
    }
  }
}

void dos_audio_toggle_mute(void) { g_muted = !g_muted; }
int  dos_audio_is_muted(void) { return g_muted; }
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
EMSCRIPTEN_KEEPALIVE void native39_set_muted(int muted) {
  if (g_audio_dev) SDL_LockAudioDevice(g_audio_dev);
  g_muted = muted ? 1 : 0;
  if (g_audio_dev) SDL_UnlockAudioDevice(g_audio_dev);
}
EMSCRIPTEN_KEEPALIVE void native39_reset_music(void) {
  if (g_audio_dev) SDL_LockAudioDevice(g_audio_dev);
  memset(g_voices, 0, sizeof(g_voices));
  memset(g_midi_sfx_voices, 0, sizeof(g_midi_sfx_voices));
  g_current_track = -1;
  g_music_fading = 0;
  g_music_fade = 1.0;
  g_tick_accum = 0.0;
  if (g_audio_dev) SDL_UnlockAudioDevice(g_audio_dev);
}
#endif
int  dos_audio_current_track(void) { return g_current_track; }
int  dos_audio_track_count(void) { return g_track_count; }
int  dos_audio_sfx_count(void) { return g_sfx_count; }
const char *dos_audio_track_name(int track_idx) {
  if (track_idx < 0 || track_idx >= DOS_AUDIO_MAX_TRACKS) return "(none)";
  return g_track_names[track_idx];
}
