#!/usr/bin/env python3
"""Automated headless playthrough + fuzzing harness for out/colonize_native39.

Exercises all major 1994 Colonization screens & overlays at ~100x speed and
flags any SIGSEGV/SIGABRT/SIGBUS, hang/timeout, UNMAPPED call, or blank screen.
"""
import os
import random
import subprocess
import sys
import time

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.path.join(REPO, "out", "colonize_native39")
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
    ("27_jamestown_colony", SAIL_TO_JAMESTOWN + ["b", "enter", "enter", "enter"], 12),
    ("28_jamestown_exit", SAIL_TO_JAMESTOWN + ["b", "enter", "enter", "enter", "esc"], 12),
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


def run_case(name, keys, timeout, map_rgb=None):
    ppm = os.path.join(OUT_DIR, f"{name}.ppm")
    if os.path.exists(ppm):
        os.remove(ppm)
    cmd = [
        BIN, "--headless", "--no-audio",
        "--timeout", str(timeout),
        "--keys", ",".join(keys),
        "--screenshot", ppm,
    ]
    t0 = time.time()
    p = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout + 5)
    dt = time.time() - t0
    out = p.stdout + "\n" + p.stderr
    has_unmapped = "UNMAPPED" in out
    has_sig = "SIGNAL " in out
    ok = (p.returncode == 0) and (not has_unmapped) and (not has_sig) and os.path.exists(ppm)
    extra_note = ""
    if ok:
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
    status = "PASS" if ok else "FAIL"
    # Extract summary line or crash backtrace
    detail = ""
    for ln in out.splitlines():
        if "Idle after" in ln or "SIGNAL " in ln or "UNMAPPED" in ln or "Saved timeout" in ln:
            detail = ln.strip()
            break
    print(f"[{status}] {name:24s} rc={p.returncode:3d} {dt:4.1f}s{extra_note}  {detail}")
    if not ok:
        # Print top 10 frames of backtrace/stderr
        for ln in out.splitlines():
            if any(k in ln for k in ("SIGNAL", "colonize_native39", "UNMAPPED", "Saved timeout")):
                print("    ", ln)
    return ok


def main():
    only = set(sys.argv[1:])
    passed = 0
    failed = 0
    map_rgb = None
    for name, keys, timeout in SCENARIOS:
        if only and name not in only:
            continue
        if run_case(name, keys, timeout, map_rgb=map_rgb):
            passed += 1
            if name == "01_turn1_map":
                map_rgb = read_ppm_rgb(os.path.join(OUT_DIR, f"{name}.ppm"))
        else:
            failed += 1

    # Add 5 deterministic random-fuzz runs if running full suite
    if not only:
        rng = random.Random(1492)
        pool = ["left", "right", "up", "down", "space", "enter", "v", "w", "f", "s", "b", "e", "f1", "f2", "f3", "f6", "f7", "esc"]
        for i in range(5):
            rkeys = BOOT_NEW_WORLD + [rng.choice(pool) for _ in range(30)]
            if run_case(f"fuzz_seed_{i}", rkeys, 12, map_rgb=map_rgb):
                passed += 1
            else:
                failed += 1

    print(f"\nSummary: {passed} passed, {failed} failed (screenshots in {OUT_DIR})")
    sys.exit(0 if failed == 0 else 1)


if __name__ == "__main__":
    main()
