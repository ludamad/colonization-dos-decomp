/* Entry point for out/colonize_native39:
 * Links ALL 37 real decompiled 1994 modules (seg000..seg005 + ovl_01..ovl_31)
 * directly onto 1 MiB virtual DOS RAM + SDL2 DOS Hardware HAL.
 *
 * Modes:
 *   --mode map  (default when --memdump is supplied): loads MEMDUMP.BIN into
 *               g_dos_ram[], invokes the REAL 1994 ovl_21_map_renderer.c +
 *               seg004_blit_crt_runtime.c directly onto VGA 0xA000:0000,
 *               presents to SDL2 (or saves --screenshot <path.ppm>).
 *   --mode boot: initializes DGROUP from --data-dir/VICEROY.EXE and enters
 *               the REAL 1994 seg000_vga_sound_startup.c dos_game_main().
 */
#include "dos_hal.h"
#ifndef __EMSCRIPTEN__
#include <execinfo.h>
#endif
#include <signal.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *s_alarm_screenshot = NULL;
static int s_session_summary_printed = 0;

static void print_session_summary_once(void) {
    uint16_t yr, tr, ip, cc;
    uint8_t gf;
    int nation = 0, ci, cols = 0, pop = 0;
    if (s_session_summary_printed || dos_hal_is_rollout_child()) return;
    s_session_summary_printed = 1;
    yr = (uint16_t)(g_dos_ds[0x538Au] | ((uint16_t)g_dos_ds[0x538Bu] << 8));
    tr = (uint16_t)(g_dos_ds[0x538Eu] | ((uint16_t)g_dos_ds[0x538Fu] << 8));
    ip = (uint16_t)(g_dos_ds[0x0104u] | ((uint16_t)g_dos_ds[0x0105u] << 8));
    gf = g_dos_ds[0x5382u];
    cc = (uint16_t)(g_dos_ds[0x539Eu] | ((uint16_t)g_dos_ds[0x539Fu] << 8));
    for (ci = 0; ci < 4; ++ci) {
        if (g_dos_ds[0x540Eu + (uint32_t)ci * 52u + 0x31u] == 0) { nation = ci; break; }
    }
    if (cc > 50u) cc = 50u;
    for (ci = 0; ci < (int)cc; ++ci) {
        const uint8_t *c = g_dos_ds + 0x5D46u + (uint32_t)ci * 202u;
        if ((int8_t)c[0x1F] > 0 && (int)c[0x1A] == nation) {
            cols++;
            pop += (int8_t)c[0x1F];
        }
    }
    native39_telemetry_finish();
    fprintf(stderr, "[native39] Session finished: Yr=%u (T%u) IndepWon=%d Col=%d Pop=%d FF=%u\n",
            (unsigned)yr, (unsigned)tr, (ip != 0u || (gf & 0x08u) != 0u) ? 1 : 0,
            cols, pop, (unsigned)g_dos_ds[0x8808u + (uint32_t)nation * 316u + 0x14u]);
}

static void crash_handler(int sig) {
#ifndef __EMSCRIPTEN__
    void *frames[32];
    int n = backtrace(frames, 32);
    int nz = 0, i;
    for (i = 0; i < DOS_VGA_SIZE; ++i) {
        if (g_dos_ram[DOS_HAL_VGA_BASE + i] != 0) nz++;
    }
    fprintf(stderr, "\n[native39] SIGNAL %d (VGA non-zero=%d/%d) backtrace (%d frames):\n",
            sig, nz, DOS_VGA_SIZE, n);
    backtrace_symbols_fd(frames, n, 2);
    if (sig == SIGALRM && s_alarm_screenshot) {
        dos_hal_save_ppm(s_alarm_screenshot);
        fprintf(stderr, "[native39] Saved timeout VGA screenshot to %s\n", s_alarm_screenshot);
    }
    _exit(sig == SIGALRM ? 0 : 128 + sig);
#else
    (void)sig;
#endif
}

/* Real 1994 entry points compiled directly from src/resident/ & src/overlays/ */
extern void ov25_program_start(int16_t argc, void *argv);
extern void redraw_entire_map(int16_t present);
extern void draw_minimap(int16_t present, int16_t nation);
extern void copy_map_to_display(void);

static int dir_has_viceroy(const char *dir) {
    char p[512];
    FILE *fp;
    if (!dir || !dir[0]) return 0;
    snprintf(p, sizeof(p), "%s/VICEROY.EXE", dir);
    fp = fopen(p, "rb");
    if (fp) { fclose(fp); return 1; }
    snprintf(p, sizeof(p), "%s/viceroy.exe", dir);
    fp = fopen(p, "rb");
    if (fp) { fclose(fp); return 1; }
    return 0;
}

static const char *auto_discover_data_dir(char *buf, size_t bufsz) {
    const char *env = getenv("COLONIZE_DATA_DIR");
    const char *home = getenv("HOME");
    const char *cands[4];
    int i;
    if (env && dir_has_viceroy(env)) return env;
    cands[0] = ".";
    cands[1] = "../colonize/var/live-game";
    cands[2] = "data";
    cands[3] = NULL;
    for (i = 0; cands[i]; ++i) {
        if (dir_has_viceroy(cands[i])) return cands[i];
    }
    if (home && home[0]) {
        snprintf(buf, bufsz, "%s/sources/colonize/var/live-game", home);
        if (dir_has_viceroy(buf)) return buf;
    }
    return ".";
}

int main(int argc, char **argv) {
    const char *data_dir = NULL;
    const char *memdump = NULL;
    const char *screenshot = NULL;
    const char *keys_csv = NULL;
    const char *keys_file = NULL;
    const char *record_keys = NULL;
    const char *snap_dir = NULL;
    const char *snap_at = NULL;
    const char *weights_file = NULL;
    const char *mlp_file = NULL;
    const char *telemetry_file = NULL;
    char *keys_file_buf = NULL;
    const char *mode = NULL;
    char auto_dir_buf[512];
    int timeout_sec = 0;
    int max_turns = 0;
    int key_delay_ms = -1;
    int sim_speed = 0;
    int fast_ai = 0;
    int autoplay = 0;
    int lookahead = 0;
    int lookahead_horizon = 25;
    int lookahead_rollouts = 3;
    int macro_lookahead = 0;
    int macro_interval = 20;
    int macro_horizon = 25;
    int macro_rollouts = 2;
    int seed_explicit = 0;
    uint32_t headless_seed = 1u;
    uint32_t post_mapgen_rng_seed = 0u;
    DosSdlConfig cfg;
    int i;

    signal(SIGSEGV, crash_handler);
    signal(SIGBUS, crash_handler);
    signal(SIGABRT, crash_handler);
    signal(SIGALRM, crash_handler);
    memset(&cfg, 0, sizeof(cfg));
    cfg.scale = 3;
    cfg.title = "Sid Meier's Colonization (Real 1994 37-Module Native Engine)";

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            fprintf(stdout,
                    "Sid Meier's Colonization — Real 1994 37-Module Native Engine (out/colonize_native39)\n"
                    "Usage: %s [options]\n"
                    "  --data-dir DIR       Path to original 1994 Colonization files (auto-discovered if omitted)\n"
                    "  --autoplay           Enable read-only g_dos_ram UI-legal autoplayer (F12 or any key to take over)\n"
                    "  --lookahead          Enable fair multi-core POSIX fork() Monte Carlo lookahead (requires --headless --no-audio)\n"
                    "  --lookahead-horizon H  Lookahead rollout horizon in turns (default 25)\n"
                    "  --lookahead-rollouts R Independent re-seeded rollouts per candidate (default 3)\n"
                    "  --weights FILE       Load policy & learned MCTS value weights (key=value)\n"
                    "  --mlp FILE           Load V1 (32->48->12) or V2 (48->64->48->22) MLP weights\n"
                    "  --difficulty D       Target difficulty for --autoplay: 0..4 or discoverer|explorer|conquistador|governor|viceroy\n"
                    "  --explore-eps P      Epsilon-greedy/softmax exploration rate for policy sampling (default 0.0)\n"
                    "  --telemetry FILE     Log per-turn 48-feature state snapshots & soft-Q rollout decisions to FILE\n"
                    "  --max-turns N        Stop cleanly after N game turns (for fast benchmark sweeps)\n"
                    "  --keys-file FILE     Replay a recorded key/mouse input tape live or headless\n"
                    "  --keys CSV           Inject inline comma-separated keys/clicks\n"
                    "  --record-keys FILE   Record all live/autoplay BIOS keys & mouse clicks to FILE\n"
                    "  --key-delay MS       Delay between injected replay/autoplay events in live mode (default 35ms)\n"
                    "  --speed 1..20        Animation & timer speed multiplier (default 1)\n"
                    "  --fast-ai            Skip AI/native turn animation delays (toggle live with Ctrl+F or Shift+F12)\n"
                    "  --seed N             Deterministic map+RNG seed (matches headless & live replay)\n"
                    "  --rng-seed N         Re-seed combat/event PRNG after map generation (same map, fresh RNG)\n"
                    "  --scale 1..5         SDL2 window integer scale factor (default 3 = 960x600)\n"
                    "  --headless           Run without SDL2 window/audio (for tests/recording)\n"
                    "  --no-audio           Disable SDL2 audio output\n"
                    "  --screenshot FILE    Save 320x200 VGA framebuffer PPM on exit/idle\n"
                    "  --timeout SEC        Exit cleanly after SEC seconds (saving --screenshot if set)\n"
                    "Hotkeys while playing live:\n"
                    "  F11                  Toggle fullscreen\n"
                    "  F12                  Pause/resume tape replay or toggle live autoplayer\n"
                    "  Ctrl+F / Shift+F12   Toggle Fast AI turns\n"
                    "  Ctrl+E               Toggle Auto-Shuttle Europe for active ship\n"
                    "  Ctrl+P               Toggle Auto-Pioneer for active pioneer\n"
                    "  Ctrl+X               Toggle Auto-Explore / Visit Villages for active unit\n"
                    "  Any key / click      Immediately pause replay/autoplay or cancel active unit auto\n",
                    argv[0]);
            return 0;
        }
        else if (strcmp(argv[i], "--data-dir") == 0 && i + 1 < argc) data_dir = argv[++i];
        else if (strcmp(argv[i], "--memdump") == 0 && i + 1 < argc) memdump = argv[++i];
        else if (strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) screenshot = argv[++i];
        else if (strcmp(argv[i], "--keys") == 0 && i + 1 < argc) keys_csv = argv[++i];
        else if (strcmp(argv[i], "--keys-file") == 0 && i + 1 < argc) keys_file = argv[++i];
        else if (strcmp(argv[i], "--record-keys") == 0 && i + 1 < argc) record_keys = argv[++i];
        else if (strcmp(argv[i], "--snap-dir") == 0 && i + 1 < argc) snap_dir = argv[++i];
        else if (strcmp(argv[i], "--snap-at") == 0 && i + 1 < argc) snap_at = argv[++i];
        else if (strcmp(argv[i], "--key-delay") == 0 && i + 1 < argc) key_delay_ms = atoi(argv[++i]);
        else if (strcmp(argv[i], "--speed") == 0 && i + 1 < argc) sim_speed = atoi(argv[++i]);
        else if (strcmp(argv[i], "--fast-ai") == 0) fast_ai = 1;
        else if (strcmp(argv[i], "--no-fast-ai") == 0) fast_ai = 0;
        else if (strcmp(argv[i], "--autoplay") == 0) autoplay = 1;
        else if (strcmp(argv[i], "--lookahead") == 0) { lookahead = 1; autoplay = 1; }
        else if (strcmp(argv[i], "--macro-lookahead") == 0) { macro_lookahead = 1; autoplay = 1; }
        else if (strcmp(argv[i], "--macro-interval") == 0 && i + 1 < argc) macro_interval = atoi(argv[++i]);
        else if (strcmp(argv[i], "--macro-horizon") == 0 && i + 1 < argc) macro_horizon = atoi(argv[++i]);
        else if (strcmp(argv[i], "--macro-rollouts") == 0 && i + 1 < argc) macro_rollouts = atoi(argv[++i]);
        else if (strcmp(argv[i], "--lookahead-horizon") == 0 && i + 1 < argc) lookahead_horizon = atoi(argv[++i]);
        else if (strcmp(argv[i], "--lookahead-rollouts") == 0 && i + 1 < argc) lookahead_rollouts = atoi(argv[++i]);
        else if (strcmp(argv[i], "--weights") == 0 && i + 1 < argc) weights_file = argv[++i];
        else if (strcmp(argv[i], "--mlp") == 0 && i + 1 < argc) mlp_file = argv[++i];
        else if (strcmp(argv[i], "--difficulty") == 0 && i + 1 < argc) {
            const char *ds = argv[++i];
            int d = 0;
            if (strcmp(ds, "discoverer") == 0 || strcmp(ds, "0") == 0) d = 0;
            else if (strcmp(ds, "explorer") == 0 || strcmp(ds, "1") == 0) d = 1;
            else if (strcmp(ds, "conquistador") == 0 || strcmp(ds, "2") == 0) d = 2;
            else if (strcmp(ds, "governor") == 0 || strcmp(ds, "3") == 0) d = 3;
            else if (strcmp(ds, "viceroy") == 0 || strcmp(ds, "4") == 0) d = 4;
            else d = atoi(ds);
            native39_set_difficulty(d);
        }
        else if (strcmp(argv[i], "--explore-eps") == 0 && i + 1 < argc) native39_set_explore_eps(atof(argv[++i]));
        else if (strcmp(argv[i], "--telemetry") == 0 && i + 1 < argc) telemetry_file = argv[++i];
        else if (strcmp(argv[i], "--max-turns") == 0 && i + 1 < argc) max_turns = atoi(argv[++i]);
        else if (strcmp(argv[i], "--timeout") == 0 && i + 1 < argc) timeout_sec = atoi(argv[++i]);
        else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            headless_seed = (uint32_t)strtoul(argv[++i], NULL, 0);
            seed_explicit = 1;
        }
        else if (strcmp(argv[i], "--rng-seed") == 0 && i + 1 < argc) {
            post_mapgen_rng_seed = (uint32_t)strtoul(argv[++i], NULL, 0);
        }
        else if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) mode = argv[++i];
        else if (strcmp(argv[i], "--scale") == 0 && i + 1 < argc) cfg.scale = atoi(argv[++i]);
        else if (strcmp(argv[i], "--headless") == 0) cfg.headless = 1;
        else if (strcmp(argv[i], "--no-audio") == 0) cfg.no_audio = 1;
    }
    if (!mode) mode = memdump ? "map" : "boot";
    if (!data_dir) data_dir = auto_discover_data_dir(auto_dir_buf, sizeof(auto_dir_buf));
    s_alarm_screenshot = screenshot;
    if (timeout_sec > 0) alarm((unsigned int)timeout_sec);
    if (seed_explicit) dos_hal_set_seed_explicit(headless_seed);
    else dos_hal_set_headless_seed(headless_seed);
    if (post_mapgen_rng_seed != 0u) dos_hal_set_post_mapgen_rng_seed(post_mapgen_rng_seed);
    if (key_delay_ms >= 0) dos_hal_set_key_delay_ms(key_delay_ms);
    if (sim_speed > 0) dos_hal_set_sim_speed(sim_speed);
    if (fast_ai) dos_hal_set_fast_ai(1);
    if (lookahead) {
        if (!cfg.headless) {
            fprintf(stderr,
                    "[mcts] Note: --lookahead uses POSIX fork() which requires --headless --no-audio\n"
                    "[mcts] (Cocoa/SDL2 is not fork-safe on macOS). Running live --autoplay without fork() lookahead.\n");
            lookahead = 0;
        } else {
            cfg.no_audio = 1;
            native39_mcts_configure(1, lookahead_horizon, lookahead_rollouts);
        }
    }
    if (macro_lookahead) {
        if (!cfg.headless) {
            fprintf(stderr,
                    "[mcts] Note: --macro-lookahead uses POSIX fork() which requires --headless --no-audio.\n");
            macro_lookahead = 0;
        } else {
            cfg.no_audio = 1;
            native39_mcts_configure_macro(1, macro_interval, macro_horizon, macro_rollouts);
        }
    }
    if (autoplay) dos_hal_set_autoplay(1);
    if (weights_file) {
        if (native39_load_weights(weights_file) != 0) {
            fprintf(stderr, "[native39] failed to load --weights: %s\n", weights_file);
            return 2;
        }
    }
    if (mlp_file) {
        if (native39_load_mlp(mlp_file) != 0) {
            fprintf(stderr, "[native39] failed to load --mlp: %s\n", mlp_file);
            return 2;
        }
    }
    if (telemetry_file) {
        if (native39_set_telemetry_path(telemetry_file) != 0) {
            fprintf(stderr, "[native39] failed to open --telemetry: %s\n", telemetry_file);
            return 2;
        }
    }
    if (max_turns > 0) native39_set_max_turns(max_turns);
    if (snap_dir && snap_at) dos_hal_set_snap_events(snap_dir, snap_at);
    if (record_keys) {
        if (dos_hal_set_record_keys(record_keys) != 0) {
            fprintf(stderr, "[native39] failed to open --record-keys: %s\n", record_keys);
            return 2;
        }
    }
    if (keys_file && !keys_csv) {
        FILE *kf = fopen(keys_file, "rb");
        if (!kf) {
            fprintf(stderr, "[native39] failed to open --keys-file: %s\n", keys_file);
            return 2;
        }
        fseek(kf, 0, SEEK_END);
        long sz = ftell(kf);
        fseek(kf, 0, SEEK_SET);
        if (sz > 0 && sz < 8 * 1024 * 1024) {
            keys_file_buf = (char *)malloc((size_t)sz + 1);
            if (keys_file_buf) {
                size_t nr = fread(keys_file_buf, 1, (size_t)sz, kf);
                keys_file_buf[nr] = '\0';
                keys_csv = keys_file_buf;
            }
        }
        fclose(kf);
    }
    if (keys_csv) dos_hal_set_scripted_keys(keys_csv, screenshot);

    if (dos_hal_init(data_dir, &cfg) != 0) {
        fprintf(stderr, "[native39] dos_hal_init failed\n");
        return 1;
    }

    if (strcmp(mode, "map") == 0) {
        if (!memdump) {
            fprintf(stderr, "[native39] --mode map requires --memdump <path>\n");
            dos_hal_shutdown();
            return 2;
        }
        if (dos_hal_load_memdump(memdump) != 0) {
            fprintf(stderr, "[native39] failed to load memdump: %s\n", memdump);
            dos_hal_shutdown();
            return 2;
        }
        if (dos_hal_load_palette_file("VICEROY.PAL") != 0) {
            dos_vga_init_fallback_palette();
        }

        fprintf(stderr, "[native39] Loaded %s into 1 MiB g_dos_ram (DS=0x237E0). Calling REAL 1994 ovl_21 redraw_entire_map(1)...\n", memdump);
        /* Clear VGA 0xA000:0000 first so we prove every pixel comes from real 1994 code! */
        memset(g_dos_ram + DOS_HAL_VGA_BASE, 0, DOS_VGA_SIZE);
        redraw_entire_map(1);
        fprintf(stderr, "[native39] REAL 1994 redraw_entire_map(1) returned cleanly!\n");

        /* Count non-zero pixels written to VGA 0xA000:0000 */
        {
            int nz = 0;
            for (i = 0; i < DOS_VGA_SIZE; ++i) {
                if (g_dos_ram[DOS_HAL_VGA_BASE + i] != 0) nz++;
            }
            fprintf(stderr, "[native39] VGA 0xA000:0000 non-zero pixels: %d / %d\n", nz, DOS_VGA_SIZE);
        }

        if (screenshot) {
            if (dos_hal_save_ppm(screenshot) == 0) {
                fprintf(stderr, "[native39] Saved real 1994 VGA framebuffer to %s\n", screenshot);
            } else {
                fprintf(stderr, "[native39] Failed to save screenshot %s\n", screenshot);
            }
        }

        if (!cfg.headless) {
            dos_hal_present_vga();
            while (dos_sdl_poll_events()) {
                DosKeyEvent ev;
                if (dos_sdl_pop_key(&ev) && (ev.key == 27 || ev.key == 'q' || ev.key == 'Q')) break;
                dos_hal_present_vga();
                dos_sdl_delay(16);
            }
        }
    } else if (strcmp(mode, "boot") == 0) {
        uint8_t arg0[] = "VICEROY.EXE";
        uint8_t *game_argv[2] = { arg0, NULL };
        if (dos_hal_load_viceroy_dgroup(data_dir) != 0) {
            fprintf(stderr, "[native39] failed to load DGROUP from %s/VICEROY.EXE\n", data_dir);
            dos_hal_shutdown();
            return 2;
        }
        fprintf(stderr, "[native39] Booting REAL 1994 ovl_25 ov25_program_start()...\n");
        atexit(print_session_summary_once);
        ov25_program_start(1, game_argv);
        if (dos_hal_is_rollout_child()) _exit(0);
        print_session_summary_once();
        if (screenshot) dos_hal_save_ppm(screenshot);
    }

    if (dos_hal_is_rollout_child()) _exit(0);
    free(keys_file_buf);
    dos_hal_shutdown();
    return 0;
}
