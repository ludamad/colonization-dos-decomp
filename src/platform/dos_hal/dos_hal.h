/* 1 MiB Virtual DOS RAM + SDL2 Hardware Abstraction Layer for running the
 * 37 real decompiled 1994 modules (seg000..seg005 + ovl_01..ovl_31) natively.
 *
 * Reuses src/platform/dos_sdl/{dos_sdl_assets.c,dos_sdl_audio.c} for SDL2
 * VGA Mode 13h presentation, keyboard/mouse input, case-insensitive file I/O,
 * and GSOUND.COL / COLDIG.BIN audio synthesis.
 */
#ifndef DOS_HAL_H
#define DOS_HAL_H

#include <stddef.h>
#include <stdint.h>
#include "../dos_sdl/dos_sdl.h"

#define DOS_HAL_RAM_SIZE      0x100000u
#define DOS_HAL_LOAD_SEG      0x0824u
#define DOS_HAL_DS_SEG        0x237Eu
#define DOS_HAL_DS_BASE       (DOS_HAL_DS_SEG << 4)
#define DOS_HAL_VGA_BASE      0xA0000u
#define DOS_HAL_HEAP_START    0x3400u   /* Conventional RAM MCB arena start */
#define DOS_HAL_HEAP_END      0x9F00u   /* 428 KiB free conventional RAM */

/* Provided by out/native39/gen_ds_layout.S */
extern uint8_t g_dos_ram[DOS_HAL_RAM_SIZE];
extern uint8_t g_dos_ds[65536];

/* Provided by out/native39/gen_host_globals.c */
extern void dos_hal_hydrate_host_structs(void);

/* Lifecycle & image loaders */
int  dos_hal_init(const char *data_dir, const DosSdlConfig *cfg);
void dos_hal_shutdown(void);
int  dos_hal_load_viceroy_dgroup(const char *data_dir);
int  dos_hal_load_memdump(const char *memdump_path);

/* Present g_dos_ram[0xA0000..0xAFA00] to SDL2 window or save PPM */
void dos_hal_present_vga(void);
int  dos_hal_save_ppm(const char *path);

/* Helper: load VICEROY.PAL into VGA DAC (0x3C8/0x3C9) */
int  dos_hal_load_palette_file(const char *filename);

/* Helper: sync DS pointer slots (current_colony, map_layers, sprite_sheet, fonts) from g_dos_ds */
void dos_hal_sync_ptr_slots_from_ds(void);

/* Live DS-backed far (seg:off) and near (DS:off) pointer slot readers */
void *dos_hal_read_far_slot(uint16_t ds_off);
void *dos_hal_read_near_slot(uint16_t ds_off);

/* Scripted key/mouse replay, recording, speed control, and read-only autoplayer. */
void dos_hal_set_scripted_keys(const char *keys_csv, const char *exit_screenshot_path);
void dos_hal_set_headless_seed(uint32_t seed);
void dos_hal_set_seed_explicit(uint32_t seed);
void dos_hal_set_key_delay_ms(int delay_ms);
void dos_hal_set_sim_speed(int speed);
void dos_hal_set_fast_ai(int enabled);
int  dos_hal_get_fast_ai(void);
int  dos_hal_set_record_keys(const char *path);
void dos_hal_set_autoplay(int enabled);
void dos_hal_set_snap_events(const char *dir, const char *indices_csv);

/* Fork-based Monte Carlo lookahead support (strictly fair rollout child isolation). */
void dos_hal_reseed_rollout(uint32_t seed);
void dos_hal_set_post_mapgen_rng_seed(uint32_t seed);
uint32_t dos_hal_get_post_mapgen_rng_seed(void);
void dos_hal_disable_recording_in_child(void);
void dos_hal_set_child_exit_hook(void (*hook)(int exit_code));
int  dos_hal_is_headless(void);
int  dos_hal_is_rollout_child(void);

/* Implemented in dos_native39_mcts.c (multi-core POSIX fork() lookahead + neural net). */
void native39_mcts_configure(int enabled, int horizon_turns, int rollouts);
void native39_mcts_configure_macro(int enabled, int interval_turns, int horizon_turns, int rollouts);
int  native39_mcts_is_enabled(void);
int  native39_load_weights(const char *path);
int  native39_load_mlp(const char *path);
void native39_set_explore_eps(double eps);
void native39_set_difficulty(int diff);
int  native39_set_telemetry_path(const char *path);
void native39_set_max_turns(int max_turns);
void native39_telemetry_finish(void);

/* Implemented in dos_native39_autoplay.c (read-only g_dos_ram observer -> UI-legal event). */
int  native39_autoplay_decide_event(
    int *out_kind, uint16_t *out_key,
    uint16_t *out_x1, uint16_t *out_y1,
    uint16_t *out_x2, uint16_t *out_y2);

/* Per-unit automation modes (100% read-only observer + UI-legal inputs;
 * mode: 1=Auto-Shuttle Europe (Ctrl+E), 2=Auto-Pioneer (Ctrl+P), 3=Auto-Explore (Ctrl+X)). */
void native39_unit_auto_toggle(int mode);
void native39_unit_auto_cancel_active(void);
int  native39_unit_auto_count(void);
const char *native39_unit_auto_active_label(void);
int  native39_unit_auto_decide_event(
    int *out_kind, uint16_t *out_key,
    uint16_t *out_x1, uint16_t *out_y1,
    uint16_t *out_x2, uint16_t *out_y2);

#endif /* DOS_HAL_H */
