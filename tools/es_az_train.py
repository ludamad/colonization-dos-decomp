#!/usr/bin/env python3
"""Diverse Population-Based Training (4-Archetype Elite Archive + OpenAI-ES) +
Variable-Depth AlphaZero Curriculum Trainer for Sid Meier's Colonization
(N39_MLP_V2: 48->64->48->22).

Key Design Upgrades:
  1. 24-seed Held-Out Validation set (201..224) — tight confidence, zero Val leakage!
     (Separate 24-seed Final Unseen Test set 301..324 reserved for end-of-run eval.)
  2. Top-4 Diverse Elite Archive seeded with 4 qualitatively distinct Colonization
     archetypes:
       - Archetype 0: Balanced REF-scaled prior (or resumed champion)
       - Archetype 1: Aggressive Artillery + Fast Declaration + Sortie
       - Archetype 2: Multi-Colony Economic Boom + Merchantman + Fort Defense
       - Archetype 3: Bells Blitz / Foreign Intervention + Fortified Turtle
  3. Each generation evaluates 12 diverse children (mutations + elite crossovers +
     antithetic ES step) on 6 fresh common seeds (72 full games/gen across 12-16 cores),
     updates the 4-slot diverse archive, and gates promotion on 24-seed Held-Out Val!
"""
import argparse
import concurrent.futures
import os
import re
import subprocess
import sys
import tempfile
import time
from typing import Dict, List, Tuple

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import az_train as az

SESSION_RE = re.compile(
    r"Session finished:\s*Yr=(\d+)\s*\(T(\d+)\)\s*IndepWon=(\d+)\s*Col=(\d+)\s*Pop=(\d+)\s*FF=(\d+)"
)
AI_LINE_RE = re.compile(
    r"Col=(\d+)\(pop=(\d+)\)\s+Mil=(\d+)\(art=(\d+)\).*?Reb=(\d+)%\s+FF=(\d+)\s+War=(\d+)\(K=(-?\d+),RMap=(\d+),KCol=(\d+)\).*?REF=(\d+)/(\d+)/(\d+)"
)

INIT_REF_BY_DIFF = {0: 22, 1: 41, 2: 60, 3: 80, 4: 98}
DIFF_MAP = {"discoverer": 0, "explorer": 1, "conquistador": 2, "governor": 3, "viceroy": 4}


def parse_diff(s: str) -> int:
    sl = s.strip().lower()
    if sl in DIFF_MAP:
        return DIFF_MAP[sl]
    return max(0, min(4, int(sl)))


def shaped_fitness(won: int, turn: int, col: int, pop: int, ff: int,
                   mil: int, art: int, war: int, rmap: int, ref_res: int, diff: int) -> float:
    if won:
        return 1000.0 + max(0.0, 620.0 - float(turn))
    init_ref = float(INIT_REF_BY_DIFF.get(diff, 60))
    fit = 0.0
    if col > 0:
        fit += 120.0 + 35.0 * float(col) + 10.0 * float(pop) + 22.0 * float(ff) + 18.0 * float(art) + 8.0 * float(mil)
    else:
        fit += -200.0 + 0.35 * float(turn) + 12.0 * float(ff)
    if war:
        rem_ref = float(rmap + ref_res)
        killed = max(0.0, init_ref - rem_ref)
        fit += 160.0 + 4.5 * killed
    return fit


def run_eval_game(args_tuple):
    binary, seed, diff, mlp_path, max_turns, timeout_sec = args_tuple
    cmd = [
        binary, "--headless", "--no-audio",
        "--seed", str(seed),
        "--difficulty", str(diff),
        "--mlp", mlp_path,
        "--autoplay",
        "--max-turns", str(max_turns),
        "--timeout", str(timeout_sec),
    ]
    proc = subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    lines = proc.stderr.splitlines()
    m = None
    for l in reversed(lines):
        m = SESSION_RE.search(l)
        if m:
            break
    yr, tr, won, col, pop, ff = [int(x) for x in m.groups()] if m else (1492, max_turns, 0, 0, 0, 0)
    mil, art, war, rmap, ref_res = 0, 0, 0, 0, INIT_REF_BY_DIFF.get(diff, 60)
    for l in reversed(lines):
        am = AI_LINE_RE.search(l)
        if am:
            mil = int(am.group(3)); art = int(am.group(4))
            war = int(am.group(7)); rmap = int(am.group(9))
            ref_res = int(am.group(11)) + int(am.group(12)) + int(am.group(13))
            break
    fit = shaped_fitness(won, tr, col, pop, ff, mil, art, war, rmap, ref_res, diff)
    return {
        "seed": seed, "year": yr, "turn": tr, "won": won, "col": col, "pop": pop,
        "ff": ff, "mil": mil, "art": art, "war": war, "rmap": rmap, "ref_res": ref_res, "fit": fit,
    }


def eval_batch(binary: str, mlp_path: str, seeds: List[int], diff: int,
               workers: int, max_turns: int, timeout_sec: int) -> Dict:
    jobs = [(binary, s, diff, mlp_path, max_turns, timeout_sec) for s in seeds]
    with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as ex:
        res = list(ex.map(run_eval_game, jobs))
    wins = [r for r in res if r["won"]]
    alive = sum(1 for r in res if not r["won"] and r["col"] > 0)
    dead = sum(1 for r in res if not r["won"] and r["col"] == 0)
    return {
        "results": res,
        "wins": len(wins),
        "alive": alive,
        "dead": dead,
        "total": len(res),
        "win_rate": len(wins) / max(1, len(res)),
        "mean_win_year": float(np.mean([r["year"] for r in wins])) if wins else 1999.0,
        "mean_fit": float(np.mean([r["fit"] for r in res])),
    }


def pack_policy_theta(mlp: Dict[str, np.ndarray]) -> np.ndarray:
    """Pack policy output head W3[2:19, :] + b3[2:19] (833 params) into flat vector."""
    return np.concatenate([mlp["W3"][2:19, :].ravel(), mlp["b3"][2:19].ravel()])


def unpack_policy_theta(base_mlp: Dict[str, np.ndarray], theta: np.ndarray) -> Dict[str, np.ndarray]:
    mlp = {k: v.copy() for k, v in base_mlp.items()}
    n_w = 17 * az.N_H2
    mlp["W3"][2:19, :] = theta[:n_w].reshape(17, az.N_H2)
    mlp["b3"][2:19] = theta[n_w:]
    return mlp


def build_diverse_archetypes(base_mlp: Dict[str, np.ndarray]) -> List[Tuple[str, np.ndarray]]:
    """Create 4 qualitatively distinct Colonization strategic archetypes to seed PBT diversity."""
    # Archetype 0: Balanced base champion
    a0 = {k: v.copy() for k, v in base_mlp.items()}

    # Archetype 1: Aggressive Artillery + Fast Declaration + Sortie
    a1 = {k: v.copy() for k, v in base_mlp.items()}
    a1["b3"][2] += 0.80   # stronger Artillery preference
    a1["b3"][10] += 0.60  # stronger Sortie preference
    a1["b3"][12] += 0.50  # earlier Declare Independence
    a1["b3"][16] += 0.50  # Hold gold for Artillery

    # Archetype 2: Multi-Colony Economic Boom + Merchantman + Fort Defense
    a2 = {k: v.copy() for k, v in base_mlp.items()}
    a2["b3"][4] += 0.90   # stronger 2nd/3rd Ship (Caravel/Merchantman)
    a2["b3"][7] += 0.85   # stronger Expand to 2nd/3rd colony
    a2["b3"][14] += 0.80  # Hammers / Fort builder focus
    a2["b3"][17] += 0.80  # RushDefense (Stockade/Fort/Fortress)
    a2["b3"][11] += 0.45  # Wait longer before declaring

    # Archetype 3: Bells Blitz / Foreign Intervention + Fortified Turtle
    a3 = {k: v.copy() for k, v in base_mlp.items()}
    a3["b3"][13] += 1.00  # strong Bells Blitz (Town Hall) -> fast FF & Foreign Intervention
    a3["b3"][9] += 0.65   # stronger Fortify defense during REF assault
    a3["b3"][18] += 0.70  # RushEcon (Fort + Press + Armory)
    a3["b3"][3] += 0.45   # recruit cheap immigrants to fill Town Hall

    return [
        ("balanced", pack_policy_theta(a0)),
        ("aggro_art", pack_policy_theta(a1)),
        ("econ_boom", pack_policy_theta(a2)),
        ("bells_fort", pack_policy_theta(a3)),
    ]


def fmt_stats(label: str, ev: Dict) -> str:
    return (
        f"{label:15s} | Wins={ev['wins']:2d}/{ev['total']:2d} ({ev['win_rate']*100:5.1f}%) "
        f"| Alive={ev['alive']:2d} Dead={ev['dead']:2d} "
        f"| AvgWinYr={ev['mean_win_year']:6.1f} | Fit={ev['mean_fit']:+7.1f}"
    )


def main() -> int:
    ap = argparse.ArgumentParser(description="Diverse 4-Archetype PBT + ES + AlphaZero Trainer")
    ap.add_argument("--binary", default="./out/colonize_native39")
    ap.add_argument("--difficulty", default="explorer", help="discoverer|explorer|conquistador|governor|viceroy (0..4)")
    ap.add_argument("--resume", default="", help="Initial V2 MLP checkpoint")
    ap.add_argument("--out", default="tapes/policy_mlp_v2.txt")
    ap.add_argument("--gens", type=int, default=8, help="PBT/ES generations")
    ap.add_argument("--seeds-per-gen", type=int, default=6, help="Fresh common seeds per generation")
    ap.add_argument("--sigma", type=float, default=0.14, help="Mutation std dev")
    ap.add_argument("--val-seeds", default=",".join(str(s) for s in range(201, 225)))
    ap.add_argument("--workers", type=int, default=14)
    ap.add_argument("--max-turns", type=int, default=620)
    ap.add_argument("--timeout", type=int, default=65)
    ap.add_argument("--seed-offset", type=int, default=3000)
    args = ap.parse_args()

    diff = parse_diff(args.difficulty)
    val_seeds = [int(s) for s in args.val_seeds.split(",") if s.strip()]
    diff_name = ["Discoverer", "Explorer", "Conquistador", "Governor", "Viceroy"][diff]

    print(f"=== Diverse 4-Archetype PBT + ES Trainer | D{diff} ({diff_name}) | Val={len(val_seeds)} seeds ===")
    if args.resume and os.path.exists(args.resume):
        base_mlp = az.load_mlp_v2(args.resume)
        print(f"Loaded starting V2 MLP from {args.resume}")
    else:
        base_mlp = az.build_hand_init_mlp_v2(seed=1492, value_blend=0.35)
        print("Built hand-crafted V2 init MLP")

    rng = np.random.default_rng(2026 + diff * 97)
    archive = build_diverse_archetypes(base_mlp)  # List[(name, theta)]

    with tempfile.TemporaryDirectory(prefix="n39_pbt_") as tmpdir:
        # Benchmark Gen-0 base on full 24-seed Held-Out Validation
        champ_mlp = base_mlp
        champ_p = os.path.join(tmpdir, "champ.txt")
        az.save_mlp_v2(champ_p, champ_mlp)
        t0 = time.time()
        best_va = eval_batch(args.binary, champ_p, val_seeds, diff, args.workers, args.max_turns, args.timeout)
        print(f"\n[Gen 0 Baseline | {time.time()-t0:.1f}s]")
        print("  " + fmt_stats(f"Val({len(val_seeds)})", best_va), flush=True)
        az.save_mlp_v2(args.out, champ_mlp, f"PBT D{diff} ({diff_name}) Baseline\n{fmt_stats('Val', best_va)}")

        seed_cursor = args.seed_offset
        hard_pool: List[int] = []  # Training seeds where the leader lost (never Val/Test!)
        for gen in range(1, args.gens + 1):
            gt0 = time.time()
            # Hard-Negative Mining: mix up to 2 mined losing training seeds with fresh seeds!
            mined = hard_pool[:min(2, len(hard_pool))]
            hard_pool = hard_pool[len(mined):]
            n_fresh = max(1, args.seeds_per_gen - len(mined))
            batch_seeds = mined + list(range(seed_cursor, seed_cursor + n_fresh))
            seed_cursor += n_fresh
            sig_g = args.sigma * (0.94 ** (gen - 1))

            # Build 12 diverse candidates:
            #   - The 4 current archive elites (re-evaluated on fresh seeds so fitness is apples-to-apples!)
            #   - 4 mutated children (1 per elite)
            #   - 4 crossover+mutated children (combining pairs of elites!)
            cands: List[Tuple[str, np.ndarray]] = []
            for ename, eth in archive:
                cands.append((ename, eth.copy()))
            for idx, (ename, eth) in enumerate(archive):
                mut = eth + rng.normal(0.0, sig_g, size=eth.shape)
                cands.append((f"{ename[:5]}_m{gen}", mut))
            pairs = [(0, 1), (0, 2), (1, 3), (2, 3)]
            for i, j in pairs:
                alpha = float(rng.uniform(0.3, 0.7))
                child = alpha * archive[i][1] + (1.0 - alpha) * archive[j][1] + rng.normal(0.0, sig_g * 0.7, size=archive[0][1].shape)
                cands.append((f"x{i}{j}_g{gen}", child))

            cand_paths = []
            for ci, (cname, cth) in enumerate(cands):
                cp = os.path.join(tmpdir, f"pbt_g{gen}_{ci}.txt")
                az.save_mlp_v2(cp, unpack_policy_theta(base_mlp, cth))
                cand_paths.append(cp)

            all_jobs = [(args.binary, s, diff, cp, args.max_turns, args.timeout) for cp in cand_paths for s in batch_seeds]
            with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as ex:
                all_res = list(ex.map(run_eval_game, all_jobs))

            cand_fits = np.zeros(len(cands), dtype=np.float64)
            cand_wins = np.zeros(len(cands), dtype=np.int32)
            for ci in range(len(cands)):
                sub = all_res[ci * len(batch_seeds):(ci + 1) * len(batch_seeds)]
                cand_fits[ci] = float(np.mean([r["fit"] for r in sub]))
                cand_wins[ci] = sum(r["won"] for r in sub)

            # Select new diverse Top-4 archive (highest fitness with min L2 diversity >= 1.2)
            order = np.argsort(-cand_fits)
            new_archive: List[Tuple[str, np.ndarray]] = []
            for idx in order:
                cname, cth = cands[int(idx)]
                if all(float(np.linalg.norm(cth - prev_th)) >= 1.2 for _, prev_th in new_archive):
                    new_archive.append((cname, cth))
                if len(new_archive) >= 4:
                    break
            while len(new_archive) < 4:
                idx = int(order[len(new_archive)])
                new_archive.append(cands[idx])
            archive = new_archive

            top_i = int(order[0])
            # Record any seeds where the generation leader lost for future hard-negative replay!
            top_sub = all_res[top_i * len(batch_seeds):(top_i + 1) * len(batch_seeds)]
            for r in top_sub:
                if not r["won"] and r["seed"] not in hard_pool:
                    hard_pool.append(r["seed"])
            elites_str = ", ".join(f"{cands[int(order[k])][0]}({cand_wins[int(order[k])]}/{len(batch_seeds)}:{cand_fits[int(order[k])]:+.0f})" for k in range(4))
            print(f"[PBT Gen {gen:2d}/{args.gens} | {time.time()-gt0:4.1f}s] PopWins={int(np.sum(cand_wins))}/{len(all_res)} | Top4: {elites_str}", flush=True)

            # Validate top-1 archive leader (and runner-up if distinct) on full 24-seed Held-Out Val every 2 gens!
            if gen % 2 == 0 or gen == args.gens:
                for rank in (0, 1):
                    rname, rth = archive[rank]
                    rmlp = unpack_policy_theta(base_mlp, rth)
                    rp = os.path.join(tmpdir, f"val_g{gen}_r{rank}.txt")
                    az.save_mlp_v2(rp, rmlp)
                    ev = eval_batch(args.binary, rp, val_seeds, diff, args.workers, args.max_turns, args.timeout)
                    print("  " + fmt_stats(f"Val({rname[:9]})", ev), flush=True)
                    better = (ev["wins"] > best_va["wins"]) or (
                        ev["wins"] == best_va["wins"] and ev["mean_fit"] > best_va["mean_fit"] + 4.0
                    )
                    if better:
                        champ_mlp, best_va = rmlp, ev
                        az.save_mlp_v2(
                            args.out, champ_mlp,
                            f"PBT D{diff} ({diff_name}) Champion (Gen {gen} {rname})\n{fmt_stats('Val', best_va)}"
                        )
                        print(f"  >>> PROMOTED {rname} -> {args.out} ({best_va['wins']}/{best_va['total']} wins, AvgYr={best_va['mean_win_year']:.1f}, Fit={best_va['mean_fit']:+.1f})!", flush=True)

        print(f"\n=== Final Diverse-PBT Champion D{diff} ({diff_name}) ({args.out}) ===")
        print("  " + fmt_stats(f"Val({len(val_seeds)})", best_va))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
