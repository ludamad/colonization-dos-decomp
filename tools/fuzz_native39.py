#!/usr/bin/env python3
"""Automated headless playthrough + fuzzing harness for out/colonize_native39.

Exercises all major 1994 Colonization screens & overlays at ~100x speed and
flags any SIGSEGV/SIGABRT/SIGBUS, hang/timeout, UNMAPPED call, or blank screen.
"""
import os
import random
import shutil
import subprocess
import sys
import tempfile
import time

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.path.join(REPO, "out", "colonize_native39")
LIVE_DATA = "/Users/adomurad/sources/colonize/var/live-game"
OUT_DIR = "/tmp/n39_fuzz"
os.makedirs(OUT_DIR, exist_ok=True)

# 9 enters: Opening -> Discoverer -> England -> Name -> History -> Crosses -> Intro -> Turn1 Tut -> Map
BOOT_NEW_WORLD = ["enter"] * 9

# Deterministic sail -> landfall -> disembark -> sentry caravel -> ready to found Jamestown
SAIL_TO_JAMESTOWN = (
    BOOT_NEW_WORLD
    + ["left"] * 12
    + ["enter", "left", "down", "left", "down", "left", "left", "down", "enter", "left"]
    + ["right"] * 5
    + ["s", "enter", "enter"]
)
OPEN_JAMESTOWN = SAIL_TO_JAMESTOWN + ["b", "enter", "enter", "enter"]

# Real 1994 late-game savegame (COLONY04.SAV, Year 1727) -> Independence Victory sequence (100% UI inputs)
LOAD_SAV4 = ["click:120:132", "down", "down", "down", "down", "enter", "space"]
ENABLE_CHEAT_UI = ["alt-w", "alt-i", "alt-n"]
ADV_REV = ["click:200:3", "click:230:72"]
DECLARE_INDEP = LOAD_SAV4 + ENABLE_CHEAT_UI + ADV_REV + ["space", "click:20:3", "click:50:88", "down", "enter"]
WAR_INTERVENE = DECLARE_INDEP + ["space"] * 8 + ADV_REV + ["space"] * 4
KING_SURRENDER_PRE = WAR_INTERVENE + ADV_REV + ["space"] * 25 + ADV_REV

SCENARIOS = [
    ("01_turn1_map", BOOT_NEW_WORLD, 8),
    ("02_sail_west_12", BOOT_NEW_WORLD + ["left"] * 12, 12),
    ("03_america_map", ["down"] + ["enter"] * 9 + ["left"] * 4, 12),
    ("04_france_game", ["enter", "enter", "down", "enter", "enter", "enter", "enter", "enter", "enter", "enter", "left", "left"], 12),
    ("05_spain_game", ["enter", "enter", "down", "down", "enter", "enter", "enter", "enter", "enter", "enter", "enter", "left", "left"], 12),
    ("06_dutch_game", ["enter", "enter", "down", "down", "down", "enter", "enter", "enter", "enter", "enter", "enter", "enter", "left", "left"], 12),
    ("07_europe_screen", BOOT_NEW_WORLD + ["e"], 10),
    ("08_report_f1_relig", BOOT_NEW_WORLD + ["f1"], 10),
    ("09_report_f2_labour", BOOT_NEW_WORLD + ["f2"], 10),
    ("10_report_f3_colony", BOOT_NEW_WORLD + ["f3"], 10),
    ("11_report_f4_foreign", BOOT_NEW_WORLD + ["f4"], 10),
    ("12_report_f5_indian", BOOT_NEW_WORLD + ["f5"], 10),
    ("13_report_f6_congress", BOOT_NEW_WORLD + ["f6"], 10),
    ("14_report_f7_naval", BOOT_NEW_WORLD + ["f7"], 10),
    ("15_report_f8_trade", BOOT_NEW_WORLD + ["f8"], 10),
    ("16_colonizopedia_f9", BOOT_NEW_WORLD + ["f9"], 10),
    ("17_menu_game_altg", BOOT_NEW_WORLD + ["alt-g"], 10),
    ("18_menu_orders_alto", BOOT_NEW_WORLD + ["alt-o"], 10),
    ("19_zoom_view_v", BOOT_NEW_WORLD + ["v", "left", "left", "v"], 10),
    ("20_save_game_ctrls", BOOT_NEW_WORLD + ["ctrl-s", "enter"], 10),
    ("21_multi_turn_sail", BOOT_NEW_WORLD + ["left"] * 40 + ["down", "enter", "left", "left", "b", "enter"], 18),
    ("22_europe_ready", BOOT_NEW_WORLD + ["e", "enter"], 10),
    ("23_save_game_dialog", BOOT_NEW_WORLD + ["alt-g", "down", "down", "down", "down", "enter"], 10),
    ("24_colonizopedia_list", BOOT_NEW_WORLD + ["alt-c", "enter"], 10),
    ("25_menu_closed_clean", BOOT_NEW_WORLD + ["alt-g", "esc"], 10),
    ("26_jamestown_woodcut", SAIL_TO_JAMESTOWN + ["b", "enter"], 12),
    ("27_jamestown_colony", OPEN_JAMESTOWN, 12),
    ("28_jamestown_exit", OPEN_JAMESTOWN + ["esc"], 12),
    ("29_mouse_click_game", BOOT_NEW_WORLD + ["click:20:3"], 10),
    ("30_colony_mouse_drag", OPEN_JAMESTOWN + ["drag:220:140:100:60", "drag:240:160:160:160", "rclick:100:60"], 12),
    ("31_europe_mouse_drag", BOOT_NEW_WORLD + ["e", "drag:40:160:180:160", "drag:240:170:120:145", "rclick:40:160"], 12),
    ("32_load_sav4_1727", LOAD_SAV4 + ["f1", "esc", "f3", "esc", "e", "esc"], 15),
    ("33_declare_indep", DECLARE_INDEP, 18),
    ("34_war_and_intervene", WAR_INTERVENE, 20),
    ("35_indep_king_surr", KING_SURRENDER_PRE + ["space"] * 5, 25),
    ("36_indep_score_hof", KING_SURRENDER_PRE + ["space"] * 8, 25),
    ("37_indep_full_exit", KING_SURRENDER_PRE + ["space"] * 10, 25),
    ("38_overworld_drag_move", BOOT_NEW_WORLD + ["drag:228:112:212:112"], 12),
    ("39_overworld_drag_cursor", BOOT_NEW_WORLD + ["hold:228:112:160:112"], 12),
    ("40_colony_worker_ui", OPEN_JAMESTOWN + ["click:310:150", "click:310:170"], 12),
]

# Hotkey/screen scenarios that MUST visibly change the screen relative to 01_turn1_map.
MUST_DIFFER_FROM_MAP = {
    "07_europe_screen",
    "08_report_f1_relig",
    "09_report_f2_labour",
    "10_report_f3_colony",
    "11_report_f4_foreign",
    "12_report_f5_indian",
    "13_report_f6_congress",
    "14_report_f7_naval",
    "15_report_f8_trade",
    "16_colonizopedia_f9",
    "17_menu_game_altg",
    "18_menu_orders_alto",
    "22_europe_ready",
    "23_save_game_dialog",
    "24_colonizopedia_list",
    "26_jamestown_woodcut",
    "27_jamestown_colony",
    "29_mouse_click_game",
    "30_colony_mouse_drag",
    "31_europe_mouse_drag",
    "33_declare_indep",
    "35_indep_king_surr",
    "36_indep_score_hof",
    "38_overworld_drag_move",
    "40_colony_worker_ui",
}


def read_ppm_rgb(path):
    raw = open(path, "rb").read()
    # Header is "P6\n320 200\n255\n"
    idx = raw.index(b"\n255\n") + 5
    return raw[idx:]


def count_diff_pixels(rgb_a, rgb_b):
    diff = 0
    for i in range(0, min(len(rgb_a), len(rgb_b)), 3):
        if rgb_a[i] != rgb_b[i] or rgb_a[i + 1] != rgb_b[i + 1] or rgb_a[i + 2] != rgb_b[i + 2]:
            diff += 1
    return diff


def count_black_at_y49(rgb):
    # Regression guard for ovl_09_status_panel (uint8_t)VGA_SCREEN_WIDTH black L-line at y=49, x=64..99
    black = 0
    for x in range(64, 100):
        off = (49 * 320 + x) * 3
        if rgb[off] == 0 and rgb[off + 1] == 0 and rgb[off + 2] == 0:
            black += 1
    return black


def make_sandbox(include_saves=True):
    sb = tempfile.mkdtemp(prefix="n39_sb_")
    if os.path.isdir(LIVE_DATA):
        for fn in os.listdir(LIVE_DATA):
            src = os.path.join(LIVE_DATA, fn)
            if not os.path.isfile(src):
                continue
            up = fn.upper()
            if up.endswith(".SAV") or up == "HALLFAME.DAT":
                if include_saves:
                    shutil.copy2(src, os.path.join(sb, fn))
            else:
                os.symlink(src, os.path.join(sb, fn))
    return sb


def run_case(name, keys, timeout, map_rgb=None, seed=None, data_dir=None, check_save_header=False):
    ppm = os.path.join(OUT_DIR, f"{name}.ppm")
    if os.path.exists(ppm):
        os.remove(ppm)
    cmd = [
        BIN, "--headless", "--no-audio",
        "--timeout", str(timeout),
        "--keys", ",".join(keys),
        "--screenshot", ppm,
    ]
    if data_dir:
        cmd.extend(["--data-dir", data_dir])
    if seed is not None:
        cmd.extend(["--seed", str(seed)])
    t0 = time.time()
    p = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout + 5)
    dt = time.time() - t0
    out = p.stdout + "\n" + p.stderr
    has_unmapped = "UNMAPPED" in out
    has_sig = "SIGNAL " in out
    has_err = "Error -" in out
    # 37_indep_full_exit legitimately exits via set_video_mode(0x03) without waiting for idle timeout
    need_ppm = (name != "37_indep_full_exit")
    ok = (p.returncode == 0) and (not has_unmapped) and (not has_sig) and (not has_err) and ((not need_ppm) or os.path.exists(ppm))
    extra_note = ""
    if ok and os.path.exists(ppm):
        rgb = read_ppm_rgb(ppm)
        if name in MUST_DIFFER_FROM_MAP and map_rgb is not None:
            dp = count_diff_pixels(rgb, map_rgb)
            extra_note = f" diff={dp}"
            if dp < 1000:
                ok = False
                extra_note += " (TOO SMALL!)"
        if name == "25_menu_closed_clean":
            b49 = count_black_at_y49(rgb)
            extra_note = f" y49_black={b49}/36"
            if b49 > 0:
                ok = False
                extra_note += " (L-LINE GLITCH!)"
    if ok and check_save_header and data_dir:
        savs = [f for f in os.listdir(data_dir) if f.upper().endswith(".SAV")]
        if not savs:
            ok = False
            extra_note += " (NO SAV WRITTEN!)"
        else:
            sp = os.path.join(data_dir, sorted(savs)[0])
            sz = os.path.getsize(sp)
            hdr = open(sp, "rb").read(10)
            extra_note += f" sav={sorted(savs)[0]}({sz}B)"
            if hdr != b"COLONIZE\x00\x1a" or sz <= 1024 or sz > 200000:
                ok = False
                extra_note += f" (BAD SAV HDR={hdr!r}!)"
    status = "PASS" if ok else "FAIL"
    detail = ""
    for ln in out.splitlines():
        if "Idle after" in ln or "SIGNAL " in ln or "UNMAPPED" in ln or "Saved timeout" in ln or "set_video_mode(0x03)" in ln:
            detail = ln.strip()
            break
    print(f"[{status}] {name:24s} rc={p.returncode:3d} {dt:4.1f}s{extra_note}  {detail}")
    if not ok:
        for ln in out.splitlines():
            if any(k in ln for k in ("SIGNAL", "colonize_native39", "UNMAPPED", "Error -", "Saved timeout")):
                print("    ", ln)
    return ok


def main():
    only = set(sys.argv[1:])
    passed = 0
    failed = 0
    map_rgb = None
    shared_sb = make_sandbox(include_saves=True)
    try:
        for name, keys, timeout in SCENARIOS:
            if only and name not in only:
                continue
            if name == "20_save_game_ctrls":
                save_sb = make_sandbox(include_saves=False)
                try:
                    ok = run_case(name, keys, timeout, map_rgb=map_rgb, data_dir=save_sb, check_save_header=True)
                finally:
                    shutil.rmtree(save_sb, ignore_errors=True)
            else:
                ok = run_case(name, keys, timeout, map_rgb=map_rgb, data_dir=shared_sb)
            if ok:
                passed += 1
                if name == "01_turn1_map":
                    map_rgb = read_ppm_rgb(os.path.join(OUT_DIR, f"{name}.ppm"))
            else:
                failed += 1

        # Add 20 deterministic chaos-fuzz runs (keys + clicks + right-clicks + drags) if running full suite
        if not only:
            pool = ["left", "right", "up", "down", "space", "enter", "v", "w", "f", "s", "b", "e",
                    "f1", "f2", "f3", "f6", "f7", "alt-g", "alt-r", "alt-c", "esc"]
            for i in range(20):
                rng = random.Random(1492 + i)
                if i % 3 == 0:
                    rkeys = list(LOAD_SAV4)
                elif i % 3 == 1:
                    rkeys = list(OPEN_JAMESTOWN)
                else:
                    rkeys = list(BOOT_NEW_WORLD)
                for _ in range(35):
                    p = rng.random()
                    if p < 0.25:
                        rkeys.append(f"click:{rng.randint(2,317)}:{rng.randint(2,197)}")
                    elif p < 0.35:
                        rkeys.append(f"rclick:{rng.randint(2,317)}:{rng.randint(2,197)}")
                    elif p < 0.55:
                        rkeys.append(f"drag:{rng.randint(5,314)}:{rng.randint(10,190)}:{rng.randint(5,314)}:{rng.randint(10,190)}")
                    else:
                        rkeys.append(rng.choice(pool))
                if run_case(f"chaos_seed_{i:02d}", rkeys, 15, map_rgb=map_rgb, seed=1492 + i, data_dir=shared_sb):
                    passed += 1
                else:
                    failed += 1
    finally:
        shutil.rmtree(shared_sb, ignore_errors=True)

    print(f"\nSummary: {passed} passed, {failed} failed (screenshots in {OUT_DIR})")
    sys.exit(0 if failed == 0 else 1)


if __name__ == "__main__":
    main()
