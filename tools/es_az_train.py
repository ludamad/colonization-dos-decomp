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
    r"Col=(\d+)\(pop=(\d+)(?:,B=([A-Z-]+):-?\d+)?\)\s+"
    r"Mil=(\d+)\(art=(\d+)(?:,drg=(\d+),st=(\d+))?\)\s+"
    r"Shp=(\d+)\(dk=\d+\)\s+Gold=(\d+)\s+Reb=(\d+)%\s+FF=(\d+)\s+"
    r"(?:Bells=(\d+)/(\d+)\(\+\d+\)\s+)?"
    r"War=(\d+)\(K=(-?\d+),RMap=(\d+),KCol=(\d+)\)\s+"
    r"(?:(?:Ally=-?\d+|Int=(\d+))\s+)?REF=(\d+)/(\d+)/(\d+)"
)

INIT_REF_BY_DIFF = {0: 22, 1: 41, 2: 60, 3: 80, 4: 98}
DIFF_MAP = {"discoverer": 0, "explorer": 1, "conquistador": 2, "governor": 3, "viceroy": 4}


def parse_diff(s: str) -> int:
    sl = s.strip().lower()
    if sl in DIFF_MAP:
        return DIFF_MAP[sl]
    return max(0, min(4, int(sl)))


def shaped_fitness(won: int, turn: int, col: int, pop: int, ff: int,
                   mil: int, art: int, war: int, rmap: int, ref_res: int, diff: int,
                   bstr: str = "-", bells: int = 0, bells_req: int = 0, interv: int = 0) -> float:
    if won:
        return 1000.0 + max(0.0, 620.0 - float(turn))
    init_ref = float(INIT_REF_BY_DIFF.get(diff, 60))
    fit = 0.0
    if col > 0:
        fit += 120.0 + 35.0 * float(col) + 10.0 * float(pop) + 22.0 * float(ff) + 18.0 * float(art) + 8.0 * float(mil)
        if "X" in bstr:
            fit += 75.0
        elif "F" in bstr:
            fit += 45.0
        elif "S" in bstr:
            fit += 15.0
        if "P" in bstr:
            fit += 30.0
        if "N" in bstr:
            fit += 60.0
    else:
        fit += -200.0 + 0.35 * float(turn) + 12.0 * float(ff)
    if war:
        rem_ref = float(rmap + ref_res)
        killed = max(0.0, init_ref - rem_ref)
        fit += 160.0 + 4.5 * killed
        if interv:
            fit += 260.0
        elif bells_req > 0:
            fit += 150.0 * min(1.0, float(bells) / float(bells_req))
    elif turn >= 500:
        # Never reward sleeping into a Year-1800 peaceful timeout without declaring independence!
        fit -= 250.0
    return min(950.0, fit)


def shaped_fitness_1550(turn: int, col: int, pop: int, ff: int,
                        art: int, drg: int, st: int, shp: int, gold: int,
                        bstr: str = "-") -> Tuple[float, int, int]:
    # Year-1550 (T60) Opening Benchmark: fast ~1s/24-seed iteration on opening colonization,
    # Early Scout gold rush, first Europe trade/specialist trips, Pop boom & FF#1-2!
    bld_val = (1400 if "X" in bstr else (700 if "F" in bstr else (250 if "S" in bstr else 0)))
    bld_val += (400 if "P" in bstr else 0) + (800 if "N" in bstr else 0) + (400 if "L" in bstr else 0)
    deployed = art * 700 + drg * 500 + st * 1900 + max(0, shp - 1) * 1400 + pop * 220 + bld_val
    eff_assets = deployed + int(0.5 * gold)
    if col <= 0:
        return (-300.0 + 1.0 * float(turn), eff_assets, 0)
    cleared = 1 if (eff_assets >= 1800 and pop >= 3 and ff >= 1) else 0
    capped_assets = min(eff_assets, 5000)
    fit = (50.0 * float(min(col, 3)) + 55.0 * float(pop) + 120.0 * float(ff) +
           60.0 * float(art) + 65.0 * float(drg) + 160.0 * float(st) +
           0.20 * float(capped_assets) + (300.0 if cleared else 0.0))
    return (fit, eff_assets, cleared)


def shaped_fitness_1650(turn: int, col: int, pop: int, ff: int,
                        art: int, drg: int, st: int, shp: int, gold: int,
                        bstr: str = "-") -> Tuple[float, int, int]:
    # Discount idle unspent cash (0.5x) vs deployed compounding assets (Pop, Specialists, Ships, Military, Buildings)
    # and cap asset bonus at 12,000g so a single lucky Treasure Train seed can't skew the batch mean!
    bld_val = (1400 if "X" in bstr else (700 if "F" in bstr else (250 if "S" in bstr else 0)))
    bld_val += (400 if "P" in bstr else 0) + (800 if "N" in bstr else 0) + (400 if "L" in bstr else 0)
    deployed = art * 700 + drg * 500 + st * 1900 + max(0, shp - 1) * 1400 + pop * 200 + bld_val
    eff_assets = deployed + int(0.5 * gold)
    if col <= 0:
        return (-300.0 + 0.5 * float(turn), eff_assets, 0)
    cleared = 1 if (eff_assets >= 5500 and (pop >= 6 or (art + drg) >= 5) and ff >= 3) else 0
    capped_assets = min(eff_assets, 12000)
    fit = (40.0 * float(min(col, 3)) + 28.0 * float(pop) + 70.0 * float(ff) +
           45.0 * float(art) + 55.0 * float(drg) + 130.0 * float(st) +
           0.14 * float(capped_assets) + (400.0 if cleared else 0.0))
    return (fit, eff_assets, cleared)


def run_eval_game(args_tuple):
    if len(args_tuple) == 8:
        binary, seed, diff, mlp_path, max_turns, timeout_sec, mode, rng_seed = args_tuple
    else:
        binary, seed, diff, mlp_path, max_turns, timeout_sec, mode = args_tuple
        rng_seed = 0
    cmd = [
        binary, "--headless", "--no-audio",
        "--seed", str(seed),
        "--difficulty", str(diff),
        "--mlp", mlp_path,
        "--autoplay",
        "--max-turns", str(max_turns),
        "--timeout", str(timeout_sec),
    ]
    if rng_seed:
        cmd.extend(["--rng-seed", str(rng_seed)])
    proc = subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    lines = proc.stderr.splitlines()
    m = None
    for l in reversed(lines):
        m = SESSION_RE.search(l)
        if m:
            break
    yr, tr, won, col, pop, ff = [int(x) for x in m.groups()] if m else (1492, max_turns, 0, 0, 0, 0)
    mil, art, drg, st, shp, gold, war, rmap, ref_res = 0, 0, 0, 0, 1, 0, 0, 0, INIT_REF_BY_DIFF.get(diff, 60)
    bstr, bells, bells_req, interv = "-", 0, 0, 0
    for l in reversed(lines):
        am = AI_LINE_RE.search(l)
        if am:
            bstr = am.group(3) if am.group(3) is not None else "-"
            mil = int(am.group(4)); art = int(am.group(5))
            drg = int(am.group(6)) if am.group(6) is not None else 0
            st = int(am.group(7)) if am.group(7) is not None else 0
            shp = int(am.group(8)); gold = int(am.group(9))
            bells = int(am.group(12)) if am.group(12) is not None else 0
            bells_req = int(am.group(13)) if am.group(13) is not None else 0
            war = int(am.group(14)); rmap = int(am.group(16))
            interv = int(am.group(18)) if am.group(18) is not None else 0
            ref_res = int(am.group(19)) + int(am.group(20)) + int(am.group(21))
            break
    assets = gold + art * 700 + drg * 500 + st * 1900 + max(0, shp - 1) * 1200 + pop * 150
    if mode == "1550":
        fit, assets, cleared = shaped_fitness_1550(tr, col, pop, ff, art, drg, st, shp, gold, bstr=bstr)
        won = cleared
    elif mode == "1650":
        fit, assets, cleared = shaped_fitness_1650(tr, col, pop, ff, art, drg, st, shp, gold, bstr=bstr)
        won = cleared
    else:
        fit = shaped_fitness(won, tr, col, pop, ff, mil, art, war, rmap, ref_res, diff,
                             bstr=bstr, bells=bells, bells_req=bells_req, interv=interv)
    return {
        "seed": seed, "year": yr, "turn": tr, "won": won, "col": col, "pop": pop,
        "ff": ff, "mil": mil, "art": art, "drg": drg, "st": st, "shp": shp, "gold": gold,
        "assets": assets, "war": war, "rmap": rmap, "ref_res": ref_res, "fit": fit,
    }


def eval_batch(binary: str, mlp_path: str, seeds: List[int], diff: int,
               workers: int, max_turns: int, timeout_sec: int, mode: str = "war") -> Dict:
    jobs = [(binary, s, diff, mlp_path, max_turns, timeout_sec, mode) for s in seeds]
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
        "mean_pop": float(np.mean([r["pop"] for r in res])),
        "mean_col": float(np.mean([r["col"] for r in res])),
        "mean_ff": float(np.mean([r["ff"] for r in res])),
        "mean_assets": float(np.mean([r["assets"] for r in res])),
        "med_assets": float(np.median([r["assets"] for r in res])),
        "p25_assets": float(np.percentile([r["assets"] for r in res], 25)),
        "mode": mode,
    }


def pack_policy_theta(mlp: Dict[str, np.ndarray]) -> np.ndarray:
    """Pack policy + strategy-gene head W3[2:22]+b3[2:22] (980) + 12 Strategy Knobs = 992 params."""
    knobs = mlp.get("knobs", az.DEFAULT_KNOBS_LOGIT).astype(np.float64)
    return np.concatenate([mlp["W3"][2:22, :].ravel(), mlp["b3"][2:22].ravel(), knobs.ravel()])


def unpack_policy_theta(base_mlp: Dict[str, np.ndarray], theta: np.ndarray) -> Dict[str, np.ndarray]:
    mlp = {k: v.copy() for k, v in base_mlp.items()}
    n_w = 20 * az.N_H2
    mlp["W3"][2:22, :] = theta[:n_w].reshape(20, az.N_H2)
    mlp["b3"][2:22] = theta[n_w:n_w + 20]
    mlp["knobs"] = np.clip(theta[n_w + 20:n_w + 32], -4.0, 4.0)
    return mlp


def build_diverse_archetypes(base_mlp: Dict[str, np.ndarray]) -> List[Tuple[str, np.ndarray]]:
    """Create 4 qualitatively distinct Colonization strategic archetypes + Strategy Genes (out[19..21])."""
    # Archetype 0: Balanced base champion (All 3 Strategy Genes ON)
    a0 = {k: v.copy() for k, v in base_mlp.items()}
    a0["b3"][19] = 0.6; a0["b3"][20] = 0.6; a0["b3"][21] = 0.6

    # Archetype 1: Aggressive Artillery + Fast Declaration + Sortie (Lean 1-Colony)
    a1 = {k: v.copy() for k, v in base_mlp.items()}
    a1["b3"][2] += 0.80   # stronger Artillery preference
    a1["b3"][10] += 0.60  # stronger Sortie preference
    a1["b3"][12] += 0.80  # earlier Declare Independence
    a1["b3"][16] += 0.50  # Hold gold for Artillery
    a1["b3"][19] = -0.6; a1["b3"][20] = -0.4; a1["b3"][21] = 0.5

    # Archetype 2: Multi-Colony Disposable Outposts + Specialist Boom (Genes 0,1,2 STRONG ON)
    a2 = {k: v.copy() for k, v in base_mlp.items()}
    a2["b3"][4] += 1.10   # stronger 2nd/3rd Ship (Caravel/Merchantman/Galleon)
    a2["b3"][3] += 0.70   # recruit cheap immigrants early
    a2["b3"][7] += 1.80   # strong Expand to 2nd/3rd resource colony
    a2["b3"][6] -= 0.80   # reduce Join-only lock
    a2["b3"][15] += 0.90  # Growth/Econ focus
    a2["b3"][18] += 0.80  # RushEcon
    a2["b3"][12] += 0.40  # Declare once ready
    a2["b3"][19] = 1.2; a2["b3"][20] = 1.2; a2["b3"][21] = 1.0

    # Archetype 3: Bells Blitz / Foreign Intervention + Fortress + Specialist Boom
    a3 = {k: v.copy() for k, v in base_mlp.items()}
    a3["b3"][13] += 1.00  # strong Bells Blitz (Town Hall) -> fast FF & Foreign Intervention
    a3["b3"][9] += 0.65   # stronger Fortify defense during REF assault
    a3["b3"][18] += 0.70  # RushEcon (Fort + Press + Armory)
    a3["b3"][3] += 0.45   # recruit cheap immigrants to fill Town Hall
    a3["b3"][12] += 0.60  # Declare Independence cleanly
    a3["b3"][19] = 0.5; a3["b3"][20] = 1.0; a3["b3"][21] = -0.4

    return [
        ("balanced", pack_policy_theta(a0)),
        ("aggro_art", pack_policy_theta(a1)),
        ("econ_boom", pack_policy_theta(a2)),
        ("bells_fort", pack_policy_theta(a3)),
    ]


def fmt_stats(label: str, ev: Dict) -> str:
    if ev.get("mode") in ("1550", "1650"):
        return (
            f"{label:15s} | Clear={ev['wins']:2d}/{ev['total']:2d} ({ev['win_rate']*100:5.1f}%) "
            f"| Col={ev['mean_col']:.2f} Pop={ev['mean_pop']:4.1f} FF={ev['mean_ff']:.1f} "
            f"EffA={ev['mean_assets']:5.0f}g(Med={ev['med_assets']:4.0f},P25={ev['p25_assets']:4.0f}) | Fit={ev['mean_fit']:+7.1f}"
        )
    return (
        f"{label:15s} | Wins={ev['wins']:2d}/{ev['total']:2d} ({ev['win_rate']*100:5.1f}%) "
        f"| Alive={ev['alive']:2d} Dead={ev['dead']:2d} "
        f"| AvgWinYr={ev['mean_win_year']:6.1f} | Fit={ev['mean_fit']:+7.1f}"
    )


def main() -> int:
    ap = argparse.ArgumentParser(description="Diverse 4-Archetype PBT + ES + AlphaZero Trainer")
    ap.add_argument("--binary", default="./out/colonize_native39")
    ap.add_argument("--difficulty", default="explorer", help="discoverer|explorer|conquistador|governor|viceroy (0..4)")
    ap.add_argument("--mode", default="war", choices=["war", "1650", "1550"], help="war=full game to 1850, 1650=Year-1650 midgame, 1550=Year-1550 opening")
    ap.add_argument("--algo", default="pbt", choices=["pbt", "es"], help="pbt=4-archetype PBT, es=Common-Random-Numbers Antithetic OpenAI-ES")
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

    print(f"=== Diverse 4-Archetype PBT + ES Trainer | D{diff} ({diff_name}) | Mode={args.mode} | Val={len(val_seeds)} seeds ===")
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
        best_va = eval_batch(args.binary, champ_p, val_seeds, diff, args.workers, args.max_turns, args.timeout, args.mode)
        print(f"\n[Gen 0 Baseline | {time.time()-t0:.1f}s]")
        print("  " + fmt_stats(f"Val({len(val_seeds)})", best_va), flush=True)
        az.save_mlp_v2(args.out, champ_mlp, f"PBT D{diff} ({diff_name}) Baseline\n{fmt_stats('Val', best_va)}")

        seed_cursor = args.seed_offset
        worst_pool: Dict[int, float] = {}  # Persistent Worst-Map Training Pool: seed -> leader_fit (never Val/Test!)

        if args.algo == "es":
            # Common-Random-Numbers Antithetic OpenAI-ES (rank-normalized, separate fast step size for 12 Strategy Knobs!)
            theta = pack_policy_theta(champ_mlp)
            mom = np.zeros_like(theta)
            n_mlp = 20 * az.N_H2 + 20  # 980 neural policy/gene params
            K_pairs = 6
            for gen in range(1, args.gens + 1):
                gt0 = time.time()
                ranked_worst = sorted(worst_pool.items(), key=lambda kv: kv[1])
                mined_maps = [s for s, _ in ranked_worst[:min(2, len(ranked_worst))]]
                mined_pairs = []
                for ms in mined_maps:
                    mined_pairs.append((ms, gen * 1009 + ms * 7 + 1))
                    mined_pairs.append((ms, gen * 1009 + ms * 7 + 2))
                n_fresh = max(2, args.seeds_per_gen - len(mined_pairs))
                fresh_pairs = [(s, 0) for s in range(seed_cursor, seed_cursor + n_fresh)]
                batch_pairs = mined_pairs + fresh_pairs
                seed_cursor += n_fresh
                sig_mlp = args.sigma * (0.95 ** (gen - 1))
                sig_knobs = 0.40 * (0.95 ** (gen - 1))

                eps_list = [rng.normal(0.0, 1.0, size=theta.shape) for _ in range(K_pairs)]
                sig_vec = np.empty_like(theta)
                sig_vec[:n_mlp] = sig_mlp
                sig_vec[n_mlp:] = sig_knobs

                cands_th = []
                cand_paths = []
                for k_i, eps in enumerate(eps_list):
                    for sgn, tag in ((+1.0, "p"), (-1.0, "m")):
                        th_c = theta + sgn * sig_vec * eps
                        cands_th.append(th_c)
                        cp = os.path.join(tmpdir, f"es_g{gen}_k{k_i}_{tag}.txt")
                        az.save_mlp_v2(cp, unpack_policy_theta(base_mlp, th_c))
                        cand_paths.append(cp)

                all_jobs = [(args.binary, ms, diff, cp, args.max_turns, args.timeout, args.mode, rs)
                            for cp in cand_paths for (ms, rs) in batch_pairs]
                with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as ex:
                    all_res = list(ex.map(run_eval_game, all_jobs))

                B = len(batch_pairs)
                fits = np.zeros(2 * K_pairs, dtype=np.float64)
                tot_wins = 0
                for ci in range(2 * K_pairs):
                    chunk = all_res[ci * B:(ci + 1) * B]
                    fits[ci] = float(np.mean([r["fit"] for r in chunk]))
                    tot_wins += sum(1 for r in chunk if r["won"])
                # Update persistent worst-map pool from best candidate on this batch
                best_ci = int(np.argmax(fits))
                for r in all_res[best_ci * B:(best_ci + 1) * B]:
                    ms = int(r["seed"])
                    worst_pool[ms] = min(worst_pool.get(ms, 1e9), float(r["fit"]))

                # Rank-normalize utilities into [-0.5, +0.5] (standard OpenAI-ES robustness against outliers!)
                order = np.argsort(fits)
                ranks = np.empty(2 * K_pairs, dtype=np.float64)
                ranks[order] = np.linspace(-0.5, 0.5, 2 * K_pairs)
                grad = np.zeros_like(theta)
                for k_i, eps in enumerate(eps_list):
                    grad += (ranks[2 * k_i] - ranks[2 * k_i + 1]) * eps
                grad /= float(K_pairs)

                lr_vec = np.empty_like(theta)
                lr_vec[:n_mlp] = sig_mlp * 0.65
                lr_vec[n_mlp:] = 0.35 * (0.95 ** (gen - 1))
                mom = 0.5 * mom + 0.5 * grad
                theta = theta + lr_vec * mom
                theta[n_mlp:] = np.clip(theta[n_mlp:], -4.0, 4.0)

                k_sig = 1.0 / (1.0 + np.exp(-theta[n_mlp:]))
                print(
                    f"[CRN-ES Gen {gen:2d}/{args.gens} | {time.time()-gt0:4.1f}s] "
                    f"PopWins={tot_wins}/{len(all_res)} | FitRange=[{fits.min():+.0f}, {fits.max():+.0f}] "
                    f"| K: TG={150+750*k_sig[0]:.0f}g VW={36*k_sig[1]:.0f} Drg={200+600*k_sig[2]:.0f}g "
                    f"Dck={k_sig[5]:.2f} Sc={k_sig[6]:.2f} ExpR={20+55*k_sig[9]:.0f}% DclS={0.5+k_sig[10]:.2f}",
                    flush=True,
                )

                if gen % 2 == 0 or gen == args.gens:
                    rmlp = unpack_policy_theta(base_mlp, theta)
                    rp = os.path.join(tmpdir, f"es_val_g{gen}.txt")
                    az.save_mlp_v2(rp, rmlp)
                    ev = eval_batch(args.binary, rp, val_seeds, diff, args.workers, args.max_turns, args.timeout, args.mode)
                    print("  " + fmt_stats(f"Val(ES_g{gen})", ev), flush=True)
                    if args.mode in ("1550", "1650"):
                        better = ev["mean_fit"] > best_va["mean_fit"] + 4.0
                    else:
                        better = (ev["wins"] > best_va["wins"]) or (
                            ev["wins"] == best_va["wins"] and ev["mean_fit"] > best_va["mean_fit"] + 4.0
                        )
                    if better:
                        champ_mlp, best_va = rmlp, ev
                        az.save_mlp_v2(
                            args.out, champ_mlp,
                            f"CRN-ES D{diff} ({diff_name}) Champion (Gen {gen})\n{fmt_stats('Val', best_va)}"
                        )
                        print(f"  >>> PROMOTED ES_g{gen} -> {args.out} ({best_va['wins']}/{best_va['total']} wins, AvgYr={best_va['mean_win_year']:.1f}, Fit={best_va['mean_fit']:+.1f})!", flush=True)

            print(f"\n=== Final CRN-ES Champion D{diff} ({diff_name}) ({args.out}) ===")
            print("  " + fmt_stats(f"Val({len(val_seeds)})", best_va))
            return 0

        for gen in range(1, args.gens + 1):
            gt0 = time.time()
            # Stratified Worst-Map + Multi-RNG Mining: take up to 2 persistent lowest-fitness
            # (resource-poor) training maps and run EACH on 2 distinct --rng-seed values (same hard
            # map, different combat/event RNG!) alongside fresh random maps every generation!
            ranked_worst = sorted(worst_pool.items(), key=lambda kv: kv[1])
            mined_maps = [s for s, _ in ranked_worst[:min(2, len(ranked_worst))]]
            mined_pairs = []
            for ms in mined_maps:
                mined_pairs.append((ms, gen * 1009 + ms * 7 + 1))
                mined_pairs.append((ms, gen * 1009 + ms * 7 + 2))
            n_fresh = max(2, args.seeds_per_gen - len(mined_pairs))
            fresh_pairs = [(s, 0) for s in range(seed_cursor, seed_cursor + n_fresh)]
            batch_pairs = mined_pairs + fresh_pairs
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

            all_jobs = [(args.binary, ms, diff, cp, args.max_turns, args.timeout, args.mode, rs) for cp in cand_paths for (ms, rs) in batch_pairs]
            with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as ex:
                all_res = list(ex.map(run_eval_game, all_jobs))

            cand_fits = np.zeros(len(cands), dtype=np.float64)
            cand_wins = np.zeros(len(cands), dtype=np.int32)
            for ci in range(len(cands)):
                sub = all_res[ci * len(batch_pairs):(ci + 1) * len(batch_pairs)]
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
            # Update persistent Worst-Map Training Pool (keep the 12 hardest/poorest training maps!)
            top_sub = all_res[top_i * len(batch_pairs):(top_i + 1) * len(batch_pairs)]
            by_map: Dict[int, List[float]] = {}
            for r in top_sub:
                by_map.setdefault(r["seed"], []).append(r["fit"])
            for ms, fits in by_map.items():
                worst_pool[ms] = float(np.mean(fits))
            if len(worst_pool) > 12:
                worst_pool = dict(sorted(worst_pool.items(), key=lambda kv: kv[1])[:12])
            elites_str = ", ".join(f"{cands[int(order[k])][0]}({cand_wins[int(order[k])]}/{len(batch_pairs)}:{cand_fits[int(order[k])]:+.0f})" for k in range(4))
            print(f"[PBT Gen {gen:2d}/{args.gens} | {time.time()-gt0:4.1f}s] PopWins={int(np.sum(cand_wins))}/{len(all_res)} | Top4: {elites_str}", flush=True)

            # Validate top-1 archive leader (and runner-up if distinct) on full 24-seed Held-Out Val every 2 gens!
            if gen % 2 == 0 or gen == args.gens:
                for rank in (0, 1):
                    rname, rth = archive[rank]
                    rmlp = unpack_policy_theta(base_mlp, rth)
                    rp = os.path.join(tmpdir, f"val_g{gen}_r{rank}.txt")
                    az.save_mlp_v2(rp, rmlp)
                    ev = eval_batch(args.binary, rp, val_seeds, diff, args.workers, args.max_turns, args.timeout, args.mode)
                    print("  " + fmt_stats(f"Val({rname[:9]})", ev), flush=True)
                    if args.mode in ("1550", "1650"):
                        better = ev["mean_fit"] > best_va["mean_fit"] + 4.0
                    else:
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
