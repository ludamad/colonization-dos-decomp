/* Minimal interactive-mode stubs for CLI MCTS/autoplay hooks when compiling
 * colonize_native39 to WebAssembly (Emscripten + SDL2 + Asyncify).
 */
#include "dos_hal.h"
#include <stddef.h>

/* dos_hal_is_rollout_child is defined in dos_hal_core.c */
void native39_mcts_configure(int enabled, int horizon_turns, int rollouts) { (void)enabled; (void)horizon_turns; (void)rollouts; }
void native39_mcts_configure_macro(int enabled, int interval_turns, int horizon_turns, int rollouts) { (void)enabled; (void)interval_turns; (void)horizon_turns; (void)rollouts; }
int  native39_mcts_is_enabled(void) { return 0; }
int  native39_load_weights(const char *path) { (void)path; return 0; }
int  native39_load_mlp(const char *path) { (void)path; return 0; }
void native39_set_explore_eps(double eps) { (void)eps; }
void native39_set_difficulty(int diff) { (void)diff; }
int  native39_set_telemetry_path(const char *path) { (void)path; return 0; }
void native39_set_max_turns(int max_turns) { (void)max_turns; }
void native39_telemetry_finish(void) {}

int native39_autoplay_decide_event(
    int *out_kind, uint16_t *out_key,
    uint16_t *out_x1, uint16_t *out_y1,
    uint16_t *out_x2, uint16_t *out_y2) {
    (void)out_kind; (void)out_key; (void)out_x1; (void)out_y1; (void)out_x2; (void)out_y2;
    return 0;
}

extern void col_patch_toggle_unit_auto(int16_t unit_index, int16_t mode);

void native39_unit_auto_toggle(int mode) {
    /* DS:0x5392 = active_unit */
    int16_t au = (int16_t)(g_dos_ds[0x5392u] | ((uint16_t)g_dos_ds[0x5393u] << 8));
    col_patch_toggle_unit_auto(au, (int16_t)mode);
}
void native39_unit_auto_cancel_active(void) {}
int  native39_unit_auto_count(void) { return 0; }
const char *native39_unit_auto_active_label(void) { return ""; }

int native39_unit_auto_decide_event(
    int *out_kind, uint16_t *out_key,
    uint16_t *out_x1, uint16_t *out_y1,
    uint16_t *out_x2, uint16_t *out_y2) {
    (void)out_kind; (void)out_key; (void)out_x1; (void)out_y1; (void)out_x2; (void)out_y2;
    return 0;
}
