#!/usr/bin/env python3
"""Recursive Self-Improvement (CEM Policy Evolution + Expert-Iteration Value Learning)
for Sid Meier's Colonization (out/colonize_native39).

Optimizes average Independence Victory turn & win rate across a strict
Train / Held-Out Validation seed split:
  - Runs headless native39 games in parallel across CPU cores.
  - Evolves strategic policy parameters via Cross-Entropy Method (CEM) + elitism.
  - Distills a 20-feature win-speed Value Function V_theta(phi(s)) from real
    self-play trajectories via weighted Ridge Regression, plugging V_theta back
    into fork() MCTS (--lookahead) for faster wins.
"""
import argparse
import concurrent.futures
import math
import os
import re
import subprocess
import sys
import tempfile
import time
from typing import Dict, List, Tuple

import numpy as np

N_FEATURES = 20
FEATURE_NAMES = [
    "turn/300", "pop/20", "cols/5", "mil/16", "art/12",
    "fathers/12", "rebel%/100", "gold/5k", "forts/3", "stockades/3",
    "enemies_near/10", "ref_res/30", "ref_map/15", "indep_war",
    "th_workers/6", "carp_workers/4", "bell_prod/10", "ships/4",
    "at_col_mil/12", "force_ratio",
]

# Policy parameter schema: (name, gen0_default, min_val, max_val, init_sigma)
POLICY_SPEC = [
    ("decl_fort_mil",     8.0,    2.0,   14.0,   2.0),
    ("decl_stockade_mil", 10.0,   3.0,   16.0,   2.5),
    ("decl_open_mil",     12.0,   3.0,   18.0,   2.5),
    ("decl_late_year",    1700.0, 1560.0,1780.0, 45.0),
    ("decl_late_mil",     6.0,    2.0,   12.0,   2.0),
    ("decl_force_year",   1740.0, 1580.0,1820.0, 45.0),
    ("art_target",        14.0,   3.0,   16.0,   3.0),
    ("recruit_max_cost",  0.0,    0.0,   600.0,  180.0),
    ("rush_buy_gold",     1200.0, 300.0, 3000.0, 400.0),
    ("rush_buy_min_art",  4.0,    0.0,   10.0,   2.0),
    ("th_pop2_thresh",    3.0,    2.0,   5.0,    1.0),
    ("th_pop3_thresh",    6.0,    3.0,   8.0,    1.5),
    ("eu_stock_thresh",   80.0,   30.0,  160.0,  25.0),
    ("war_sortie_mil",    4.0,    1.0,   10.0,   1.8),
    ("war_hunt_mil",      6.0,    2.0,   12.0,   2.0),
]

SESSION_RE = re.compile(
    r"Session finished:\s*Yr=(\d+)\s*\(T(\d+)\)\s*IndepWon=(\d+)\s*Col=(\d+)\s*Pop=(\d+)\s*FF=(\d+)"
)


def default_weights() -> Dict[str, float]:
    w = {name: val for name, val, _, _, _ in POLICY_SPEC}
    w["use_learned_value"] = 0.0
    w["value_blend"] = 0.70
    w["turn_penalty"] = 0.0
    w["v_bias"] = 0.0
    for i in range(N_FEATURES):
        w[f"v_w{i}"] = 0.0
    return w


def clamp_policy(w: Dict[str, float]) -> Dict[str, float]:
    out = dict(w)
    for name, _, lo, hi, _ in POLICY_SPEC:
        out[name] = float(max(lo, min(hi, out[name])))
    if out["th_pop3_thresh"] < out["th_pop2_thresh"] + 1.0:
        out["th_pop3_thresh"] = min(8.0, out["th_pop2_thresh"] + 1.0)
    if out["decl_force_year"] < out["decl_late_year"]:
        out["decl_force_year"] = out["decl_late_year"]
    return out


def write_weights_file(path: str, w: Dict[str, float], comment: str = "") -> None:
    with open(path, "w") as fp:
        fp.write("# Sid Meier's Colonization native39 learned weights\n")
        if comment:
            for line in comment.strip().splitlines():
                fp.write(f"# {line}\n")
        for name, _, _, _, _ in POLICY_SPEC:
            fp.write(f"{name}={w[name]:.4f}\n")
        fp.write(f"turn_penalty={w.get('turn_penalty', 0.0):.4f}\n")
        fp.write(f"use_learned_value={int(round(w.get('use_learned_value', 0.0)))}\n")
        fp.write(f"value_blend={w.get('value_blend', 0.70):.4f}\n")
        fp.write(f"v_bias={w.get('v_bias', 0.0):.6f}\n")
        for i in range(N_FEATURES):
            fp.write(f"v_w{i}={w.get(f'v_w{i}', 0.0):.6f}\n")


def load_weights_file(path: str) -> Dict[str, float]:
    w = default_weights()
    with open(path, "r") as fp:
        for line in fp:
            line = line.strip()
            if not line or line.startswith("#") or "=" not in line:
                continue
            k, v = line.split("=", 1)
            w[k.strip()] = float(v.strip())
    return w


def score_game(won: int, turn: int, pop: int, ff: int) -> float:
    if won:
        return 1000.0 - float(turn)
    return -250.0 + 8.0 * float(ff) + 4.0 * float(pop)


def parse_telemetry(path: str) -> Tuple[List[np.ndarray], float, int]:
    """Parse state snapshots & final outcome from a --telemetry file."""
    states: List[np.ndarray] = []
    won = 0
    end_turn = 600
    end_pop = 0
    end_ff = 0
    if not os.path.exists(path):
        return states, -250.0, 0
    with open(path, "r") as fp:
        for line in fp:
            parts = line.strip().split()
            if not parts:
                continue
            if parts[0] == "S" and len(parts) >= 3 + N_FEATURES:
                feats = np.array([float(x) for x in parts[3:3 + N_FEATURES]], dtype=np.float64)
                states.append(feats)
            elif parts[0] == "T" and len(parts) >= 4 + N_FEATURES:
                end_turn = int(parts[1])
                won = int(parts[3])
                feats = np.array([float(x) for x in parts[4:4 + N_FEATURES]], dtype=np.float64)
                end_pop = int(round(feats[1] * 20.0))
                end_ff = int(round(feats[5] * 12.0))
                states.append(feats)
    return states, score_game(won, end_turn, end_pop, end_ff), won


def run_single_game(args_tuple):
    (binary, seed, weights_path, max_turns, timeout_sec,
     use_lookahead, horizon, rollouts, want_telemetry, tmpdir) = args_tuple
    telem_path = os.path.join(tmpdir, f"t_{seed}_{os.getpid()}_{time.time_ns()}.txt") if want_telemetry else None
    cmd = [
        binary, "--headless", "--no-audio",
        "--seed", str(seed),
        "--autoplay",
        "--max-turns", str(max_turns),
        "--timeout", str(timeout_sec),
    ]
    if weights_path:
        cmd += ["--weights", weights_path]
    if telem_path:
        cmd += ["--telemetry", telem_path]
    if use_lookahead:
        cmd += [
            "--lookahead",
            "--lookahead-horizon", str(horizon),
            "--lookahead-rollouts", str(rollouts),
        ]
    t0 = time.time()
    proc = subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    dt = time.time() - t0
    m = None
    for line in reversed(proc.stderr.splitlines()):
        m = SESSION_RE.search(line)
        if m:
            break
    if m:
        yr, turn, won, col, pop, ff = [int(x) for x in m.groups()]
    else:
        yr, turn, won, col, pop, ff = 1492, max_turns, 0, 0, 0, 0
    states: List[np.ndarray] = []
    if telem_path:
        states, _, _ = parse_telemetry(telem_path)
        try:
            os.remove(telem_path)
        except OSError:
            pass
    sc = score_game(won, turn, pop, ff)
    return {
        "seed": seed, "year": yr, "turn": turn, "won": won,
        "col": col, "pop": pop, "ff": ff, "score": sc,
        "elapsed": dt, "states": states,
    }


def evaluate_weights(
    binary: str,
    weights: Dict[str, float],
    seeds: List[int],
    workers: int,
    max_turns: int,
    timeout_sec: int,
    tmpdir: str,
    use_lookahead: bool = False,
    horizon: int = 20,
    rollouts: int = 2,
    want_telemetry: bool = True,
) -> Dict:
    wpath = os.path.join(tmpdir, f"w_{time.time_ns()}.txt")
    write_weights_file(wpath, weights)
    jobs = [
        (binary, s, wpath, max_turns, timeout_sec,
         use_lookahead, horizon, rollouts, want_telemetry, tmpdir)
        for s in seeds
    ]
    results = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as ex:
        for res in ex.map(run_single_game, jobs):
            results.append(res)
    try:
        os.remove(wpath)
    except OSError:
        pass
    wins = [r for r in results if r["won"]]
    mean_score = float(np.mean([r["score"] for r in results]))
    win_rate = len(wins) / max(1, len(results))
    mean_win_turn = float(np.mean([r["turn"] for r in wins])) if wins else float(max_turns)
    mean_win_year = float(np.mean([r["year"] for r in wins])) if wins else 1999.0
    return {
        "results": results,
        "mean_score": mean_score,
        "wins": len(wins),
        "total": len(results),
        "win_rate": win_rate,
        "mean_win_turn": mean_win_turn,
        "mean_win_year": mean_win_year,
    }


def fit_value_function(
    replay_X: List[np.ndarray],
    replay_y: List[float],
    replay_w: List[float],
    l2_alpha: float = 25.0,
) -> Tuple[float, np.ndarray, float]:
    """Fit weighted L2-regularized Ridge Regression V_theta(phi(s)) -> win-speed score.
    Masks out f[13] (indep_war) so MCTS cannot reward-hack premature war declaration."""
    import warnings
    X = np.vstack(replay_X).copy()
    X[:, 13] = 0.0  # Prevent Goodhart shortcut on raw indep_war flag
    y = np.array(replay_y, dtype=np.float64)
    sw = np.array(replay_w, dtype=np.float64)
    Xb = np.hstack([np.ones((X.shape[0], 1), dtype=np.float64), X])
    W_sqrt = np.sqrt(sw)[:, None]
    Xw = Xb * W_sqrt
    yw = y * np.sqrt(sw)
    reg = l2_alpha * np.eye(Xb.shape[1], dtype=np.float64)
    reg[0, 0] = 1e-4  # Don't penalize intercept
    with warnings.catch_warnings():
        warnings.simplefilter("ignore", RuntimeWarning)
        theta = np.linalg.solve(Xw.T @ Xw + reg, Xw.T @ yw)
        preds = Xb @ theta
    theta[1 + 13] = 0.0
    ss_res = float(np.sum(sw * (y - preds) ** 2))
    y_mean = float(np.sum(sw * y) / np.sum(sw))
    ss_tot = float(np.sum(sw * (y - y_mean) ** 2)) + 1e-9
    r2 = 1.0 - ss_res / ss_tot
    return float(theta[0]), theta[1:], r2


def fmt_summary(label: str, ev: Dict) -> str:
    return (
        f"{label:14s} | Wins={ev['wins']:2d}/{ev['total']:2d} ({ev['win_rate']*100:5.1f}%) "
        f"| AvgWinYr={ev['mean_win_year']:6.1f} (T{ev['mean_win_turn']:5.1f}) "
        f"| Score={ev['mean_score']:+7.1f}"
    )


def main() -> int:
    ap = argparse.ArgumentParser(description="Recursive self-improvement for colonize_native39")
    ap.add_argument("--binary", default="./out/colonize_native39")
    ap.add_argument("--generations", type=int, default=4)
    ap.add_argument("--pop", type=int, default=8, help="Policy candidates per generation")
    ap.add_argument("--workers", type=int, default=12)
    ap.add_argument("--max-turns", type=int, default=560)
    ap.add_argument("--timeout", type=int, default=25)
    ap.add_argument("--train-seeds", default="1492,1776,42,101,102,103,104,105,106,107,108,109")
    ap.add_argument("--val-seeds", default="201,202,203,204,205,206,207,208")
    ap.add_argument("--lookahead-seeds", default="1492,103,201,203",
                    help="Seeds to benchmark Gen-0 vs Learned-Value fork() --lookahead")
    ap.add_argument("--lookahead-horizon", type=int, default=18)
    ap.add_argument("--lookahead-rollouts", type=int, default=2)
    ap.add_argument("--out", default="tapes/learned_weights.txt")
    ap.add_argument("--rng-seed", type=int, default=7)
    args = ap.parse_args()

    train_seeds = [int(s) for s in args.train_seeds.split(",") if s.strip()]
    val_seeds = [int(s) for s in args.val_seeds.split(",") if s.strip()]
    mcts_seeds = [int(s) for s in args.lookahead_seeds.split(",") if s.strip()]
    rng = np.random.default_rng(args.rng_seed)

    if not os.path.exists(args.binary):
        print(f"ERROR: binary not found: {args.binary}", file=sys.stderr)
        return 1

    print("=== Colonization Recursive Self-Improvement (CEM + Expert Iteration) ===")
    print(f"Train seeds ({len(train_seeds)}): {train_seeds}")
    print(f"Held-out Val ({len(val_seeds)}): {val_seeds}")
    print(f"Generations={args.generations}, Pop={args.pop}, Workers={args.workers}, MaxTurns={args.max_turns}")
    print()

    replay_X: List[np.ndarray] = []
    replay_y: List[float] = []
    replay_w: List[float] = []

    def ingest_eval(ev: Dict) -> None:
        for r in ev["results"]:
            if not r["states"]:
                continue
            # Up-weight faster victories (Advantage-Weighted / Elite Regression)
            wt = 1.0
            if r["won"]:
                wt = 2.5 if r["turn"] <= 320 else 1.8
            for st in r["states"]:
                replay_X.append(st)
                replay_y.append(r["score"])
                replay_w.append(wt)

    with tempfile.TemporaryDirectory(prefix="n39_selfimp_") as tmpdir:
        # Generation 0 Baseline
        gen0_w = default_weights()
        t0 = time.time()
        g0_train = evaluate_weights(
            args.binary, gen0_w, train_seeds, args.workers, args.max_turns, args.timeout, tmpdir,
        )
        g0_val = evaluate_weights(
            args.binary, gen0_w, val_seeds, args.workers, args.max_turns, args.timeout, tmpdir,
            want_telemetry=False,
        )
        ingest_eval(g0_train)
        print(f"[Gen 0 Baseline | {time.time()-t0:.1f}s]")
        print("  " + fmt_summary("Train", g0_train))
        print("  " + fmt_summary("Held-Out Val", g0_val))
        print()

        champ_w = dict(gen0_w)
        champ_train = g0_train
        champ_val = g0_val
        mu = {name: val for name, val, _, _, _ in POLICY_SPEC}
        sigma = {name: s for name, _, _, _, s in POLICY_SPEC}

        # Seed Gen-1 exploration with a few smart speedrun & high-win-rate priors
        speed_priors = [
            {"decl_fort_mil": 5.0, "decl_stockade_mil": 6.0, "decl_open_mil": 7.0,
             "decl_late_year": 1630.0, "decl_late_mil": 5.0, "decl_force_year": 1680.0,
             "art_target": 10.0, "recruit_max_cost": 140.0, "rush_buy_gold": 900.0,
             "th_pop2_thresh": 2.0, "th_pop3_thresh": 4.0, "eu_stock_thresh": 60.0,
             "war_sortie_mil": 3.0, "war_hunt_mil": 5.0},
            {"decl_fort_mil": 6.0, "decl_stockade_mil": 7.0, "decl_open_mil": 8.0,
             "decl_late_year": 1660.0, "decl_late_mil": 5.0, "decl_force_year": 1710.0,
             "art_target": 12.0, "recruit_max_cost": 120.0, "rush_buy_gold": 1000.0,
             "th_pop2_thresh": 2.0, "th_pop3_thresh": 4.0, "eu_stock_thresh": 60.0,
             "war_sortie_mil": 3.0, "war_hunt_mil": 5.0},
            {"decl_fort_mil": 5.0, "decl_stockade_mil": 6.0, "decl_open_mil": 7.0,
             "decl_late_year": 1605.0, "decl_late_mil": 4.0, "decl_force_year": 1650.0,
             "art_target": 8.0, "recruit_max_cost": 180.0, "rush_buy_gold": 800.0,
             "th_pop2_thresh": 2.0, "th_pop3_thresh": 3.5, "eu_stock_thresh": 55.0,
             "war_sortie_mil": 2.0, "war_hunt_mil": 4.0},
        ]

        for gen in range(1, args.generations + 1):
            gt0 = time.time()
            cands: List[Dict[str, float]] = []
            if gen == 1:
                for sp in speed_priors:
                    cw = dict(champ_w)
                    cw.update(sp)
                    cands.append(clamp_policy(cw))
            while len(cands) < args.pop:
                cw = dict(champ_w)
                for name, _, _, _, _ in POLICY_SPEC:
                    cw[name] = mu[name] + float(rng.normal(0.0, sigma[name]))
                cands.append(clamp_policy(cw))

            scored = []
            for ci, cw in enumerate(cands):
                ev = evaluate_weights(
                    args.binary, cw, train_seeds, args.workers, args.max_turns, args.timeout, tmpdir,
                )
                ingest_eval(ev)
                scored.append((ev["mean_score"], cw, ev))

            scored.sort(key=lambda x: x[0], reverse=True)
            best_sc, best_cw, best_ev = scored[0]

            # Update CEM distribution from top elite K=3 (including current champion)
            pool = [(champ_train["mean_score"], champ_w)] + [(s, w) for s, w, _ in scored]
            pool.sort(key=lambda x: x[0], reverse=True)
            elites = [w for _, w in pool[:3]]
            for name, _, _, _, init_s in POLICY_SPEC:
                vals = [e[name] for e in elites]
                mu[name] = float(np.mean(vals))
                emp_std = float(np.std(vals))
                sigma[name] = max(init_s * 0.25, 0.55 * sigma[name] + 0.45 * emp_std)

            promoted = False
            if best_sc > champ_train["mean_score"] + 1e-6:
                val_ev = evaluate_weights(
                    args.binary, best_cw, val_seeds, args.workers, args.max_turns, args.timeout, tmpdir,
                    want_telemetry=False,
                )
                champ_w = dict(best_cw)
                champ_train = best_ev
                champ_val = val_ev
                promoted = True

            # Distill Value Function V_theta from accumulated self-play trajectories!
            v_bias, v_w, r2 = fit_value_function(replay_X, replay_y, replay_w, l2_alpha=15.0)
            champ_w["v_bias"] = v_bias
            for i in range(N_FEATURES):
                champ_w[f"v_w{i}"] = float(v_w[i])
            champ_w["use_learned_value"] = 1.0
            champ_w["value_blend"] = 0.25
            champ_w["turn_penalty"] = 8.0

            print(f"[Gen {gen} | {time.time()-gt0:.1f}s | {'PROMOTED' if promoted else 'kept champ'} | "
                  f"TrajStates={len(replay_X)} V_theta R^2={r2:.3f}]")
            print("  " + fmt_summary("Train", champ_train))
            print("  " + fmt_summary("Held-Out Val", champ_val))

        print("\n=== Top Learned Value Function Weights V_theta(phi(s)) -> (1000 - win_turn) ===")
        ranked_f = sorted(range(N_FEATURES), key=lambda i: abs(champ_w[f"v_w{i}"]), reverse=True)
        for i in ranked_f[:8]:
            print(f"  f[{i:2d}] {FEATURE_NAMES[i]:16s}: {champ_w[f'v_w{i}']:+8.2f}")

        print("\n=== Evolved Policy Parameters (Gen 0 -> Final Champion) ===")
        for name, dval, _, _, _ in POLICY_SPEC:
            if abs(champ_w[name] - dval) > 1e-3:
                print(f"  {name:18s}: {dval:7.1f} -> {champ_w[name]:7.1f}")

        # Verify Expert Iteration closed loop: Gen-0 fork() MCTS vs Learned-Value fork() MCTS!
        mcts_summary = ""
        if mcts_seeds:
            print(f"\n=== Closed-Loop Fork-MCTS Verification on {len(mcts_seeds)} seeds {mcts_seeds} ===")
            t_m0 = time.time()
            m0 = evaluate_weights(
                args.binary, gen0_w, mcts_seeds, 1,
                args.max_turns, max(180, args.timeout * 6), tmpdir,
                use_lookahead=True, horizon=args.lookahead_horizon, rollouts=args.lookahead_rollouts,
                want_telemetry=False,
            )
            m1 = evaluate_weights(
                args.binary, champ_w, mcts_seeds, 1,
                args.max_turns, max(180, args.timeout * 6), tmpdir,
                use_lookahead=True, horizon=args.lookahead_horizon, rollouts=args.lookahead_rollouts,
                want_telemetry=False,
            )
            print("  " + fmt_summary("Gen-0 MCTS", m0))
            print("  " + fmt_summary("Learned MCTS", m1))
            print(f"  (Lookahead A/B took {time.time()-t_m0:.1f}s)")
            mcts_summary = (
                f"Lookahead A/B ({mcts_seeds}): Gen-0 {m0['wins']}/{m0['total']} AvgYr={m0['mean_win_year']:.1f} (T{m0['mean_win_turn']:.1f}) "
                f"-> Learned {m1['wins']}/{m1['total']} AvgYr={m1['mean_win_year']:.1f} (T{m1['mean_win_turn']:.1f})"
            )

        comment = (
            f"Generated by tools/self_improve.py ({args.generations} gens, {len(replay_X)} trajectory states)\n"
            f"Gen-0 Train: {g0_train['wins']}/{g0_train['total']} AvgYr={g0_train['mean_win_year']:.1f} (T{g0_train['mean_win_turn']:.1f}) Score={g0_train['mean_score']:+.1f}\n"
            f"Final Train: {champ_train['wins']}/{champ_train['total']} AvgYr={champ_train['mean_win_year']:.1f} (T{champ_train['mean_win_turn']:.1f}) Score={champ_train['mean_score']:+.1f}\n"
            f"Gen-0 Val:   {g0_val['wins']}/{g0_val['total']} AvgYr={g0_val['mean_win_year']:.1f} (T{g0_val['mean_win_turn']:.1f}) Score={g0_val['mean_score']:+.1f}\n"
            f"Final Val:   {champ_val['wins']}/{champ_val['total']} AvgYr={champ_val['mean_win_year']:.1f} (T{champ_val['mean_win_turn']:.1f}) Score={champ_val['mean_score']:+.1f}\n"
            + (mcts_summary + "\n" if mcts_summary else "")
        )
        os.makedirs(os.path.dirname(args.out) or ".", exist_ok=True)
        write_weights_file(args.out, champ_w, comment=comment)
        print(f"\nSaved learned Champion weights -> {args.out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
