#!/usr/bin/env python3
"""Automated UI-legal play sequence & multi-seed autonomous demo for out/colonize_native39.

Drives the native 64-bit C + SDL2 port exclusively through UI-legal keyboard
and mouse events (zero cheats, zero memory writes).

Examples:
  # Watch an automated early-game play sequence live in the SDL2 window (with audio):
  python3 tools/auto_play_demo.py --watch

  # Run the same sequence headlessly and save PNG/PPM screenshots:
  python3 tools/auto_play_demo.py --headless --out /tmp/n39_demo

  # Verify reactive multi-seed autonomous play (sail -> landfall -> found colony)
  # across multiple distinct random maps:
  python3 tools/auto_play_demo.py --multi-seed --seeds 1492,1607,1776
"""
import argparse
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import time

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.path.join(REPO, "out", "colonize_native39")
DEFAULT_DATA = "/Users/adomurad/sources/colonize/var/live-game"

# Start a fresh 1492 New World game (Discoverer, England, default leader/nation).
BOOT_NEW_WORLD = ["enter"] * 9

# Deterministic 1492 automated play sequence (seed=1):
#  1) Boot 1492 New World
#  2) Sail West across the Atlantic, make landfall, disembark colonists, sentry Caravel
#  3) Found Jamestown (plays authentic COLDIG[13] colony-founding fanfare)
#  4) Inspect Jamestown colony screen (Town Hall / Carpenter / Fisherman worker offsets)
#  5) Exit Jamestown back to overworld map
DEMO_SEQUENCE = (
    BOOT_NEW_WORLD
    + ["left"] * 12
    + ["enter", "left", "down", "left", "down", "left", "left", "down", "enter", "left"]
    + ["right"] * 5
    + ["s", "enter", "enter"]
    + ["b", "enter", "enter", "enter"]
    + ["click:310:150", "click:310:170", "esc"]
)


def make_sandbox(data_dir):
    sb = tempfile.mkdtemp(prefix="n39_demo_sb_")
    for fn in os.listdir(data_dir):
        src = os.path.join(data_dir, fn)
        if not os.path.isfile(src):
            continue
        up = fn.upper()
        if up.endswith(".SAV") or up == "HALLFAME.DAT":
            continue
        os.symlink(src, os.path.join(sb, fn))
    return sb


def parse_sav_summary(sav_path):
    d = open(sav_path, "rb").read()
    hdr = d[16:158]
    year, autumn, turn = struct.unpack_from("<HHH", hdr, 0x0A)
    vc, uc, cc = struct.unpack_from("<HHH", hdr, 0x1A)
    pos = 158 + 4 * 52 + 24
    colonies = []
    for _ in range(cc):
        cb = d[pos : pos + 202]
        pos += 202
        colonies.append({
            "x": cb[0], "y": cb[1],
            "name": cb[2:26].split(b"\x00")[0].decode("latin1", "replace"),
            "nation": cb[26], "pop": cb[31],
        })
    units = []
    for i in range(uc):
        ub = d[pos : pos + 28]
        pos += 28
        units.append({
            "id": i, "x": ub[0], "y": ub[1], "type": ub[2],
            "owner": ub[3] & 0x0F, "moves": ub[5], "order": ub[8],
        })
    return {
        "year": year, "autumn": autumn, "turn": turn,
        "colonies": colonies, "units": units,
    }


def find_sav(sb):
    savs = sorted(f for f in os.listdir(sb) if f.upper().endswith(".SAV"))
    if not savs:
        return None
    # Keep slot 0 canonical if only a non-00 save (e.g. COLONY09.SAV) was created
    if "COLONY00.SAV" in [s.upper() for s in savs]:
        for s in savs:
            if s.upper() == "COLONY00.SAV":
                return os.path.join(sb, s)
    src = os.path.join(sb, savs[0])
    dst = os.path.join(sb, "COLONY00.SAV")
    os.rename(src, dst)
    return dst


def run_step(sb, keys, seed=1, headless=True, save=False, screenshot=None, timeout=20, load_slot0=False):
    seq = []
    if load_slot0:
        seq.extend(["click:120:132", "enter", "enter"])
    seq.extend(keys)
    if save:
        seq.extend(["click:20:3", "click:50:63", "enter", "enter"])
    cmd = [BIN, "--data-dir", sb, "--seed", str(seed), "--timeout", str(timeout), "--keys", ",".join(seq)]
    if headless:
        cmd.extend(["--headless", "--no-audio"])
    if screenshot:
        cmd.extend(["--screenshot", screenshot])
    p = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout + 10)
    if save:
        # Normalize to COLONY00.SAV so subsequent load_slot0 loads the latest save cleanly
        savs = sorted(f for f in os.listdir(sb) if f.upper().endswith(".SAV"))
        if len(savs) > 1:
            newest = max((os.path.join(sb, f) for f in savs), key=os.path.getmtime)
            dst = os.path.join(sb, "COLONY00.SAV")
            if os.path.abspath(newest) != os.path.abspath(dst):
                shutil.move(newest, dst)
            for f in os.listdir(sb):
                if f.upper().endswith(".SAV") and f.upper() != "COLONY00.SAV":
                    os.remove(os.path.join(sb, f))
        else:
            find_sav(sb)
    return p.returncode, p.stdout + "\n" + p.stderr


def run_demo(args):
    sb = make_sandbox(args.data_dir)
    os.makedirs(args.out, exist_ok=True)
    shot = os.path.join(args.out, "demo_end.ppm") if args.headless else None
    try:
        t0 = time.time()
        print(f"Running automated play sequence ({'headless' if args.headless else 'live SDL2'}, seed={args.seed})...")
        rc, out = run_step(
            sb, DEMO_SEQUENCE, seed=args.seed, headless=args.headless,
            save=args.headless, screenshot=shot, timeout=args.timeout,
        )
        dt = time.time() - t0
        sav = os.path.join(sb, "COLONY00.SAV")
        if rc == 0 and "SIGNAL " not in out and "UNMAPPED" not in out:
            summary = ""
            if os.path.exists(sav):
                st = parse_sav_summary(sav)
                my_cols = [c["name"] for c in st["colonies"] if c["nation"] == 0]
                summary = f" | year={st['year']}{'A' if st['autumn'] else 'S'} colonies={my_cols}"
            print(f"[PASS] demo finished in {dt:.1f}s{summary}")
            if shot and os.path.exists(shot):
                print(f"       screenshot: {shot}")
            return 0
        print(f"[FAIL] demo rc={rc} dt={dt:.1f}s")
        print(out[-600:])
        return 1
    finally:
        shutil.rmtree(sb, ignore_errors=True)


def run_multi_seed(args):
    """Reactive autonomous early-game loop across multiple random seeds.

    On each seed: boots a fresh 1492 map, sails West until landfall, disembarks
    onto the first coastal tile, and founds the first colony using only UI-legal inputs.
    """
    seeds = [int(s.strip()) for s in args.seeds.split(",") if s.strip()]
    passed = 0
    for seed in seeds:
        sb = make_sandbox(args.data_dir)
        try:
            t0 = time.time()
            # 1) Boot fresh random map on this seed and save turn 0
            rc, out = run_step(sb, BOOT_NEW_WORLD, seed=seed, headless=True, save=True, timeout=15)
            sav = os.path.join(sb, "COLONY00.SAV")
            if rc != 0 or not os.path.exists(sav):
                print(f"[FAIL] seed={seed}: failed to boot & save (rc={rc})")
                continue

            # 2) Sail West reactively until a colonist disembarks onto land (pos != ship_pos) and founds a colony!
            founded = None
            bak = os.path.join(sb, "_step_bak.tmp")
            for step in range(40):
                st = parse_sav_summary(sav)
                my_cols = [c for c in st["colonies"] if c["nation"] == 0]
                if my_cols:
                    founded = my_cols[0]
                    break
                ships = [u for u in st["units"] if u["owner"] == 0 and u["type"] >= 13 and u["x"] < 100]
                ship_pos = {(s["x"], s["y"]) for s in ships}
                disembarked = [
                    u for u in st["units"]
                    if u["owner"] == 0 and u["type"] < 13 and u["x"] < 100 and (u["x"], u["y"]) not in ship_pos
                ]
                if disembarked:
                    # Sentry Caravel if active, then press 'b' to found colony (accept default name)
                    for trial in [
                        ["b", "enter", "enter", "enter", "esc"],
                        ["s", "b", "enter", "enter", "enter", "esc"],
                        ["enter", "b", "enter", "enter", "enter", "esc"],
                        ["s", "enter", "b", "enter", "enter", "enter", "esc"],
                        ["b", "enter", "enter", "esc"],
                        ["s", "b", "enter", "enter", "esc"],
                    ]:
                        shutil.copy2(sav, bak)
                        run_step(sb, trial, seed=seed, headless=True, save=True, load_slot0=True)
                        st2 = parse_sav_summary(sav)
                        my_cols = [c for c in st2["colonies"] if c["nation"] == 0]
                        if my_cols:
                            founded = my_cols[0]
                            break
                        shutil.copy2(bak, sav)
                    if founded:
                        break
                    # If tile wasn't buildable (e.g. ocean-adjacent mountain/village), step 1 tile inland
                    for step_dir in [["left"], ["home"], ["end"], ["down"], ["up"], ["s", "left"], ["s", "down"], ["s", "up"]]:
                        shutil.copy2(sav, bak)
                        run_step(sb, step_dir + ["enter"], seed=seed, headless=True, save=True, load_slot0=True)
                        st2 = parse_sav_summary(sav)
                        if st2["units"] != st["units"]:
                            break
                        shutil.copy2(bak, sav)
                    continue

                # Caravel still at sea: sail West; handle Continent Name / Landfall (Down + Enter) cleanly!
                sx0, sy0 = (ships[0]["x"], ships[0]["y"]) if ships else (0, 0)
                progressed = False
                for seq, need_disembark in [
                    (["left", "down", "enter"], True),
                    (["left", "enter", "left", "down", "enter"], True),
                    (["left", "enter", "down", "enter"], True),
                    (["home", "down", "enter"], True),
                    (["end", "down", "enter"], True),
                    (["down", "down", "enter"], True),
                    (["up", "down", "enter"], True),
                    (["left"], False),
                    (["enter", "left"], False),
                    (["home"], False),
                    (["end"], False),
                    (["down"], False),
                    (["up"], False),
                ]:
                    shutil.copy2(sav, bak)
                    run_step(sb, seq, seed=seed, headless=True, save=True, load_slot0=True)
                    st2 = parse_sav_summary(sav)
                    ships2 = [u for u in st2["units"] if u["owner"] == 0 and u["type"] >= 13 and u["x"] < 100]
                    sp2 = {(s["x"], s["y"]) for s in ships2}
                    dis2 = [u for u in st2["units"] if u["owner"] == 0 and u["type"] < 13 and u["x"] < 100 and (u["x"], u["y"]) not in sp2]
                    moved_ship = bool(ships2 and (ships2[0]["x"], ships2[0]["y"]) != (sx0, sy0))
                    if need_disembark and not dis2:
                        shutil.copy2(bak, sav)
                        continue
                    if dis2 or moved_ship:
                        progressed = True
                        break
                    shutil.copy2(bak, sav)
                if not progressed:
                    run_step(sb, ["enter", "enter"], seed=seed, headless=True, save=True, load_slot0=True)

            dt = time.time() - t0
            st = parse_sav_summary(sav)
            if founded:
                passed += 1
                print(f"[PASS] seed={seed:5d} -> founded {founded['name']} at ({founded['x']},{founded['y']}) in {st['year']} ({dt:.1f}s)")
            else:
                print(f"[FAIL] seed={seed:5d} -> did not found colony within 25 steps (year={st['year']}, {dt:.1f}s)")
        finally:
            shutil.rmtree(sb, ignore_errors=True)

    print(f"\nMulti-seed summary: {passed}/{len(seeds)} seeds founded a colony autonomously.")
    return 0 if passed == len(seeds) else 1


def main():
    ap = argparse.ArgumentParser(description="Automated UI-legal play sequence for colonize_native39")
    ap.add_argument("--data-dir", default=DEFAULT_DATA, help="Path to 1994 Colonization game assets")
    ap.add_argument("--seed", type=int, default=1, help="RNG seed for --watch/--headless demo")
    ap.add_argument("--watch", action="store_true", help="Run live in SDL2 window with audio")
    ap.add_argument("--headless", action="store_true", help="Run headlessly at max speed")
    ap.add_argument("--multi-seed", action="store_true", help="Run reactive autonomous loop across multiple seeds")
    ap.add_argument("--seeds", default="1,1492,1607,1776", help="Comma-separated seeds for --multi-seed")
    ap.add_argument("--out", default="/tmp/n39_demo", help="Directory for headless screenshots")
    ap.add_argument("--timeout", type=int, default=45, help="Timeout in seconds")
    args = ap.parse_args()

    if not args.watch and not args.multi_seed:
        args.headless = True
    if args.multi_seed:
        sys.exit(run_multi_seed(args))
    sys.exit(run_demo(args))


if __name__ == "__main__":
    main()
