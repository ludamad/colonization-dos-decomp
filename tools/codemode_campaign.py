#!/usr/bin/env python3
"""
LLM-in-the-Loop "Code Mode" Multi-Colony Viceroy Beam-Search Driver.

Plays a 100% UI-legal, deterministic, bit-exact replayable Colonization game on
out/colonize_native39 by advancing in strategic checkpoints (beam width B=2),
branching parallel speculative C strategies (`N39_SPEC_PLAN=0..4` x MLPs),
enforcing genuine multi-colony empire growth (penalizing 1-colony cheese),
and saving the winning self-contained `.keys` tape at every stage.

Usage:
    python3 tools/codemode_campaign.py --seed 301 --difficulty 4 --out-dir /tmp/cm_301
"""
import argparse
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys
import time


def parse_status(stderr_text):
    won = 1 if "INDEPENDENCE VICTORY" in stderr_text else 0
    last = None
    for line in stderr_text.splitlines():
        if "[native39-ai] Yr " in line:
            last = line
    info = {
        "won": won, "yr": 1492, "turn": 0, "col": 0, "pop": 0, "bstr": "-",
        "mil": 0, "art": 0, "drg": 0, "st": 0, "shp": 0, "gold": 0,
        "reb": 0, "ff": 0, "bells": 0, "war": 0, "rmap": 0, "kcol": 0,
        "intv": 0, "ref": 98, "line": last or "NONE"
    }
    if last:
        m = re.search(
            r"Yr (\d+) \(T(\d+)\).*?Col=(\d+)\(pop=(\d+),B=([^:]+):[^\)]+\) "
            r"Mil=(\d+)\(art=(\d+),drg=(\d+),st=(\d+)\) Shp=(\d+).*?Gold=(-?\d+) "
            r"Reb=(\d+)% FF=(\d+) Bells=(\d+)/\d+.*?War=(\d+)\(K=-?\d+,RMap=(\d+),KCol=(\d+)\) "
            r"Int=(\d+) REF=(\d+)/(\d+)/(\d+)", last
        )
        if m:
            (yr, t, col, pop, bstr, mil, art, drg, st, shp, gold, reb, ff,
             bells, war, rmap, kcol, intv, r1, r2, r3) = m.groups()
            info.update({
                "yr": int(yr), "turn": int(t), "col": int(col), "pop": int(pop),
                "bstr": bstr, "mil": int(mil), "art": int(art), "drg": int(drg),
                "st": int(st), "shp": int(shp), "gold": int(gold), "reb": int(reb),
                "ff": int(ff), "bells": int(bells), "war": int(war),
                "rmap": int(rmap), "kcol": int(kcol), "intv": int(intv),
                "ref": int(r1) + int(r2) + int(r3),
            })
    return info


def score_empire(st, target_turn):
    if st["won"]:
        # Huge bonus for genuine multi-colony Independence Victory!
        return 1_000_000.0 + (st["col"] * 50_000.0) + (st["pop"] * 2_000.0) - st["turn"] * 100.0
    if st["col"] == 0:
        return -500_000.0
    sc = 0.0
    # Strongly reward genuine multi-colony empires (3-10+ colonies) & hard-reject 1-colony cheese after T140!
    sc += min(st["col"], 10) * 1100.0
    if target_turn >= 140 and st["col"] < 2:
        sc -= 50_000.0
    sc += st["pop"] * 260.0
    sc += st["mil"] * 220.0 + st["art"] * 260.0 + st["drg"] * 180.0 + st["st"] * 350.0
    sc += st["shp"] * 250.0
    sc += st["ff"] * 350.0
    sc += st["gold"] * 0.35
    b = st["bstr"]
    if "X" in b: sc += 1400.0
    elif "F" in b: sc += 800.0
    elif "S" in b: sc += 350.0
    if "L" in b: sc += 400.0
    if "P" in b: sc += 350.0
    if "N" in b: sc += 550.0
    if "C" in b: sc += 700.0
    if st["war"]:
        sc += st["intv"] * 4000.0
        sc += st["bells"] * 0.4
        sc -= st["ref"] * 120.0 + st["rmap"] * 90.0 + st["kcol"] * 3000.0
    else:
        sc += min(st["reb"], 100) * 6.0
    return sc


def run_stage_branch(args):
    idx, seed, diff, prev_tape, plan, mlp, max_turns, out_tape, timeout = args
    env = os.environ.copy()
    env["N39_SPEC_PLAN"] = str(plan)
    cmd = [
        "./out/colonize_native39", "--headless", "--no-audio",
        "--autoplay", "--difficulty", str(diff), "--seed", str(seed),
        "--mlp", mlp, "--record-keys", out_tape, "--timeout", str(timeout)
    ]
    if prev_tape:
        cmd += ["--keys-file", prev_tape]
    if max_turns > 0:
        cmd += ["--max-turns", str(max_turns)]
    p = subprocess.run(cmd, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    st = parse_status(p.stderr)
    st["score"] = score_empire(st, max_turns if max_turns > 0 else 600)
    st["tape"] = out_tape
    st["plan"] = plan
    st["mlp"] = os.path.basename(mlp)
    return idx, st


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--seed", type=int, default=301)
    ap.add_argument("--difficulty", type=int, default=4)
    ap.add_argument("--out-dir", type=str, default="/tmp/cm_301")
    ap.add_argument("--beam", type=int, default=2)
    ap.add_argument("--workers", type=int, default=8)
    args = ap.parse_args()

    os.makedirs(args.out_dir, exist_ok=True)
    t_start = time.time()

    # Stage 0: Speculative Landfall Search (--lookahead) from T0 -> T40
    t40_tape = os.path.join(args.out_dir, "stage0_t40.keys")
    print(f"[CodeMode] Stage 0 (Speculative Landfall T0->T40) on D{args.difficulty} seed {args.seed}...")
    cmd0 = [
        "./out/colonize_native39", "--headless", "--no-audio", "--autoplay",
        "--lookahead", "--lookahead-horizon", "35", "--lookahead-rollouts", "2",
        "--difficulty", str(args.difficulty), "--seed", str(args.seed),
        "--mlp", "tapes/policy_mlp_v2_viceroy_1650.txt",
        "--max-turns", "40", "--record-keys", t40_tape, "--timeout", "45"
    ]
    p0 = subprocess.run(cmd0, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    st0 = parse_status(p0.stderr)
    print(f"  Stage 0 result: {st0['line']}")
    beam = [t40_tape]

    stages = [100, 160, 220, 290, 360, 440, 500, 0]  # 0 = play to endgame / victory!
    mlps = [
        "tapes/policy_mlp_v2_viceroy_1650.txt",
        "tapes/policy_mlp_v2_explorer.txt",
    ]
    plan_names = ["def", "azt", "exp", "bel", "mil"]

    best_overall = None
    for si, tgt_turn in enumerate(stages, 1):
        jobs = []
        jidx = 0
        for bi, ptape in enumerate(beam):
            # Fan out 5 strategies on primary MLP + 2 key strategies on secondary MLP
            for plan in range(5):
                ot = os.path.join(args.out_dir, f"s{si}_t{tgt_turn}_b{bi}_p{plan}_m0.keys")
                jobs.append((jidx, args.seed, args.difficulty, ptape, plan, mlps[0], tgt_turn, ot, 55))
                jidx += 1
            for plan in [1, 2, 4]:
                ot = os.path.join(args.out_dir, f"s{si}_t{tgt_turn}_b{bi}_p{plan}_m1.keys")
                jobs.append((jidx, args.seed, args.difficulty, ptape, plan, mlps[1], tgt_turn, ot, 55))
                jidx += 1

        t_s = time.time()
        with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as ex:
            results = list(ex.map(run_stage_branch, jobs))
        results.sort(key=lambda r: r[1]["score"], reverse=True)
        print(f"\n[CodeMode] Stage {si} (-> T{tgt_turn if tgt_turn else 'END'}, {len(jobs)} branches, {time.time()-t_s:.1f}s):")
        for rank, (_, st) in enumerate(results[:4], 1):
            print(f"  #{rank} sc={st['score']:9.0f} ({plan_names[st['plan']]}/{st['mlp'][:12]}) WIN={st['won']}: {st['line']}")

        # Keep top B distinct trajectories
        new_beam = []
        seen_lines = set()
        for _, st in results:
            if st["line"] in seen_lines:
                continue
            seen_lines.add(st["line"])
            new_beam.append(st["tape"])
            if len(new_beam) >= args.beam:
                break
        beam = new_beam
        best_overall = results[0][1]
        if best_overall["won"]:
            win_tape = os.path.join(args.out_dir, f"VICTORY_D{args.difficulty}_s{args.seed}.keys")
            shutil.copyfile(best_overall["tape"], win_tape)
            print(f"\n*** MULTI-COLONY VICTORY FOUND! Saved tape -> {win_tape} (total {time.time()-t_start:.1f}s) ***")
            return

    if best_overall:
        final_tape = os.path.join(args.out_dir, f"BEST_D{args.difficulty}_s{args.seed}.keys")
        shutil.copyfile(best_overall["tape"], final_tape)
        print(f"\n[CodeMode] Best endgame tape saved -> {final_tape} (total {time.time()-t_start:.1f}s)")


if __name__ == "__main__":
    main()
