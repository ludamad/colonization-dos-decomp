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
#include <execinfo.h>
#include <signal.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *s_alarm_screenshot = NULL;

static void crash_handler(int sig) {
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
    const char *mode = NULL;
    char auto_dir_buf[512];
    int timeout_sec = 0;
    uint32_t headless_seed = 1u;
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
        if (strcmp(argv[i], "--data-dir") == 0 && i + 1 < argc) data_dir = argv[++i];
        else if (strcmp(argv[i], "--memdump") == 0 && i + 1 < argc) memdump = argv[++i];
        else if (strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) screenshot = argv[++i];
        else if (strcmp(argv[i], "--keys") == 0 && i + 1 < argc) keys_csv = argv[++i];
        else if (strcmp(argv[i], "--timeout") == 0 && i + 1 < argc) timeout_sec = atoi(argv[++i]);
        else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) headless_seed = (uint32_t)strtoul(argv[++i], NULL, 0);
        else if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) mode = argv[++i];
        else if (strcmp(argv[i], "--scale") == 0 && i + 1 < argc) cfg.scale = atoi(argv[++i]);
        else if (strcmp(argv[i], "--headless") == 0) cfg.headless = 1;
        else if (strcmp(argv[i], "--no-audio") == 0) cfg.no_audio = 1;
    }
    if (!mode) mode = memdump ? "map" : "boot";
    if (!data_dir) data_dir = auto_discover_data_dir(auto_dir_buf, sizeof(auto_dir_buf));
    s_alarm_screenshot = screenshot;
    if (timeout_sec > 0) alarm((unsigned int)timeout_sec);
    dos_hal_set_headless_seed(headless_seed);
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
        ov25_program_start(1, game_argv);
        if (screenshot) dos_hal_save_ppm(screenshot);
    }

    dos_hal_shutdown();
    return 0;
}
