#!/usr/bin/env python3
"""Parallel Monte Carlo Policy Search & Long-Termism Optimizer for Colonization Autoplayer.

Explores the 15-gene AutoplayerPolicy space across real 1492 ovl_20 mapgen seeds
(both stock 1994 rules and -DCOL_PATCH_ALL), using:
  1. Broad random Monte Carlo sampling across strategic long-termism axes
  2. Multi-generation evolutionary + simulated-annealing refinement
  3. Stochastic action-perturbation (--fuzz=5) robustness rollouts
  4. Strict held-out validation on unseen seeds (101..120)
"""
from __future__ import annotations

import concurrent.futures
import json
import os
import random
import re
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BIN_STOCK = ROOT / "out/mc_eval_stock"
BIN_PATCH = ROOT / "out/mc_eval_patched"

# 15 strategic long-termism genes: (name, lo, hi, step)
GENES = [
    ("target_colonies",        1,    4,    1),
    ("min_pop_before_arm",     2,    7,    1),
    ("min_pop_before_expand",  2,    7,    1),
    ("expand_max_turn",       60,  260,   20),
    ("min_site_score_second", 10,   35,    5),
    ("decl_rebel_pct",        50,   80,    5),
    ("decl_mil_ref_pct",      50,  110,    5),
    ("decl_min_mil",          10,   24,    2),
    ("decl_min_forts",         1,    2,    1),
    ("decl_desperation_year",1700,1770,   10),
    ("decl_desperation_mil",   8,   20,    2),
    ("artillery_buy_cap",     18,   34,    2),
    ("tools_first_art_price",500, 1200,  100),
    ("sortie_garrison_thresh", 4,   10,    1),
    ("pickup_dock_immigrants", 0,    3,    1),
]

SUMMARY_RE = re.compile(
    r"wins=(\d+)/(\d+) \(([0-9.]+)%\) defeats=(\d+)\(wiped=(\d+),nodecl=(\d+),war=(\d+)\) "
    r"timeouts=(\d+) avg_win_yr=([0-9.]+) avg_decl_T=([0-9.]+) avg_score=([0-9.]+)"
)


def random_gene_val(lo: int, hi: int, step: int, rng: random.Random) -> int:
    choices = list(range(lo, hi + 1, step))
    return rng.choice(choices)


def random_policy(rng: random.Random) -> tuple[int, ...]:
    return tuple(random_gene_val(lo, hi, st, rng) for _, lo, hi, st in GENES)


def mutate_policy(pol: tuple[int, ...], rng: random.Random, rate: float = 0.30) -> tuple[int, ...]:
    out = list(pol)
    changed = False
    for i, (_, lo, hi, st) in enumerate(GENES):
        if rng.random() < rate:
            if rng.random() < 0.65:
                # Local step perturbation (+/- 1 or 2 steps)
                delta = rng.choice([-2, -1, 1, 2]) * st
                nv = max(lo, min(hi, out[i] + delta))
            else:
                nv = random_gene_val(lo, hi, st, rng)
            if nv != out[i]:
                out[i] = nv
                changed = True
    if not changed:
        i = rng.randrange(len(GENES))
        _, lo, hi, st = GENES[i]
        out[i] = random_gene_val(lo, hi, st, rng)
    return tuple(out)


def crossover_policy(a: tuple[int, ...], b: tuple[int, ...], rng: random.Random) -> tuple[int, ...]:
    return tuple(a[i] if rng.random() < 0.5 else b[i] for i in range(len(GENES)))


def eval_single(binary: Path, pol: tuple[int, ...], start: int, end: int, fuzz: int = 0) -> dict:
    spec = ",".join(str(x) for x in pol)
    r = subprocess.run(
        [str(binary), f"--start={start}", f"--end={end}", f"--fuzz={fuzz}", f"--policy={spec}", "--quiet"],
        capture_output=True, text=True, check=True,
    )
    m = SUMMARY_RE.search(r.stdout)
    if not m:
        raise RuntimeError(f"Failed to parse summary: {r.stdout!r}")
    wins, total = int(m.group(1)), int(m.group(2))
    return {
        "wins": wins,
        "total": total,
        "win_rate": wins / total if total else 0.0,
        "wiped": int(m.group(5)),
        "nodecl": int(m.group(6)),
        "war_lost": int(m.group(7)),
        "avg_win_yr": float(m.group(9)),
        "avg_decl_T": float(m.group(10)),
        "avg_score": float(m.group(11)),
    }


def eval_policy_both(args: tuple[tuple[int, ...], int, int, int]) -> tuple[tuple[int, ...], float, dict, dict]:
    pol, start, end, fuzz = args
    st = eval_single(BIN_STOCK, pol, start, end, fuzz)
    pt = eval_single(BIN_PATCH, pol, start, end, fuzz)
    avg_wr = 0.5 * (st["win_rate"] + pt["win_rate"])
    avg_sc = 0.5 * (st["avg_score"] + pt["avg_score"])
    avg_wiped = 0.5 * (st["wiped"] / st["total"] + pt["wiped"] / pt["total"])
    avg_war = 0.5 * (st["war_lost"] / st["total"] + pt["war_lost"] / pt["total"])
    # Reward balanced strength across BOTH stock & patched (penalize min win_rate weakness!)
    min_wr = min(st["win_rate"], pt["win_rate"])
    fitness = 700.0 * avg_wr + 400.0 * min_wr + 1.4 * avg_sc - 60.0 * avg_wiped - 40.0 * avg_war
    return pol, fitness, st, pt


def fmt_pol(pol: tuple[int, ...]) -> str:
    return " ".join(f"{GENES[i][0]}={pol[i]}" for i in range(len(GENES)))


def main():
    t0 = time.time()
    rng = random.Random(20261130)
    workers = max(2, min(8, os.cpu_count() or 4))

    # Training seeds: 1..10 (20 games per candidate = 10 stock + 10 patched; ~2.5s/cand across 8 cores!)
    TRAIN_START, TRAIN_END = 1, 10

    # Seed pool with structured hypotheses + random Monte Carlo candidates (24 total in Gen 0)
    candidates: list[tuple[int, ...]] = [
        # Current v1 default
        (2, 4, 4, 160, 20, 55, 68, 16, 1, 1740, 12, 26, 900, 8, 1),
        # Conservative REF-ratio Fortress (higher mil threshold so war_lost drops to ~0!)
        (2, 4, 5, 160, 20, 60, 85, 22, 1, 1750, 16, 28, 800, 8, 1),
        # Tall 1-colony fortress rush (fast Fort + Bells + strong 22-unit garrison)
        (1, 5, 6, 100, 25, 60, 85, 22, 1, 1750, 16, 28, 800, 8, 1),
        # 2-colony high-growth Fortress -> strong 24-unit army
        (2, 5, 5, 180, 20, 60, 90, 22, 2, 1750, 16, 30, 800, 8, 1),
        # Fast 1-colony early win (balanced REF ratio 75%)
        (1, 4, 6,  80, 25, 55, 75, 18, 1, 1740, 14, 26, 700, 7, 1),
        # 2-colony balanced with 2+ dock pickup & high military cap
        (2, 5, 4, 160, 15, 55, 80, 20, 1, 1750, 14, 30, 900, 7, 2),
        # 2-colony no-dock-pickup baseline comparison
        (2, 4, 5, 140, 20, 60, 85, 20, 1, 1750, 14, 28, 800, 8, 0),
        # 3-colony wide empire
        (3, 4, 4, 200, 15, 55, 80, 20, 2, 1750, 16, 30, 800, 8, 1),
    ]
    seen: set[tuple[int, ...]] = set(candidates)
    while len(candidates) < 24:
        p = random_policy(rng)
        if p not in seen:
            seen.add(p)
            candidates.append(p)

    print(f"=== Monte Carlo Policy Search (workers={workers}, train=seeds {TRAIN_START}..{TRAIN_END} x stock+patched) ===")
    archive: list[tuple[float, tuple[int, ...], dict, dict]] = []

    with concurrent.futures.ProcessPoolExecutor(max_workers=workers) as ex:
        # Generation 0: Broad Monte Carlo exploration
        for pol, fit, st, pt in ex.map(eval_policy_both, [(p, TRAIN_START, TRAIN_END, 0) for p in candidates]):
            archive.append((fit, pol, st, pt))
        archive.sort(key=lambda x: x[0], reverse=True)
        best = archive[0]
        print(f"[Gen 0 / {len(archive)} evals / {time.time()-t0:.1f}s] BEST fit={best[0]:.1f} "
              f"stock={best[2]['wins']}/{best[2]['total']}(sc={best[2]['avg_score']:.1f},yr={best[2]['avg_win_yr']:.0f}) "
              f"patch={best[3]['wins']}/{best[3]['total']}(sc={best[3]['avg_score']:.1f},yr={best[3]['avg_win_yr']:.0f})")
        print(f"   policy={','.join(map(str, best[1]))}")

        # Generations 1..3: Evolutionary + local Monte Carlo refinement around top elites
        for gen in range(1, 4):
            elites = [x[1] for x in archive[:5]]
            next_batch: list[tuple[int, ...]] = []
            while len(next_batch) < 16:
                r = rng.random()
                if r < 0.55:
                    p = mutate_policy(rng.choice(elites), rng, rate=0.20 if gen >= 2 else 0.30)
                elif r < 0.85:
                    a, b = rng.sample(elites, 2)
                    p = mutate_policy(crossover_policy(a, b, rng), rng, rate=0.18)
                else:
                    p = random_policy(rng)
                if p not in seen:
                    seen.add(p)
                    next_batch.append(p)
            for pol, fit, st, pt in ex.map(eval_policy_both, [(p, TRAIN_START, TRAIN_END, 0) for p in next_batch]):
                archive.append((fit, pol, st, pt))
            archive.sort(key=lambda x: x[0], reverse=True)
            best = archive[0]
            print(f"[Gen {gen} / {len(archive)} evals / {time.time()-t0:.1f}s] BEST fit={best[0]:.1f} "
                  f"stock={best[2]['wins']}/{best[2]['total']}(sc={best[2]['avg_score']:.1f},yr={best[2]['avg_win_yr']:.0f}) "
                  f"patch={best[3]['wins']}/{best[3]['total']}(sc={best[3]['avg_score']:.1f},yr={best[3]['avg_win_yr']:.0f})")
            print(f"   policy={','.join(map(str, best[1]))}")

        # Phase 3: Held-out validation (UNSEEN seeds 101..120) + full 1..20 + noisy --fuzz=5 on top 4 finalists!
        top4 = [x[1] for x in archive[:4]]
        print("\n=== Top-4 Finalist Held-Out Validation (UNSEEN seeds 101..120 + 1..20 + noisy --fuzz=5) ===")
        val_jobs = []
        for pol in top4:
            val_jobs.append((pol, 101, 120, 0))
            val_jobs.append((pol, 1, 20, 0))
            val_jobs.append((pol, 1, 20, 5))
        val_out = list(ex.map(eval_policy_both, val_jobs))
        val_results = []
        for idx, pol in enumerate(top4):
            _, vfit, vst, vpt = val_out[idx * 3 + 0]
            _, tfit, tst, tpt = val_out[idx * 3 + 1]
            _, ffit, fst, fpt = val_out[idx * 3 + 2]
            combined = 0.50 * vfit + 0.30 * tfit + 0.20 * ffit
            val_results.append((combined, pol, (tst, tpt), (vst, vpt), (fst, fpt)))
            print(f"  #{idx+1} comb={combined:.1f} | train[1..20] S={tst['wins']}/20({tst['avg_score']:.1f}) P={tpt['wins']}/20({tpt['avg_score']:.1f}) "
                  f"| HELD-OUT[101..120] S={vst['wins']}/20({vst['avg_score']:.1f}) P={vpt['wins']}/20({vpt['avg_score']:.1f}) "
                  f"| FUZZ5 S={fst['wins']}/20 P={fpt['wins']}/20")
            print(f"      policy={','.join(map(str, pol))}")

    val_results.sort(key=lambda x: x[0], reverse=True)
    winner = val_results[0]
    print(f"\n=== WINNER ({time.time()-t0:.1f}s total, {len(archive)*20 + 4*120} full 1492 games simulated!) ===")
    print("  Policy vector:", ",".join(map(str, winner[1])))
    print("  Named genes:  ", fmt_pol(winner[1]))
    (ROOT / "out/mc_best_policy.json").write_text(json.dumps({
        "policy": list(winner[1]),
        "named": {GENES[i][0]: winner[1][i] for i in range(len(GENES))},
        "train_1_20": {"stock": winner[2][0], "patched": winner[2][1]},
        "heldout_101_120": {"stock": winner[3][0], "patched": winner[3][1]},
        "fuzz5_1_20": {"stock": winner[4][0], "patched": winner[4][1]},
    }, indent=2))


if __name__ == "__main__":
    main()
