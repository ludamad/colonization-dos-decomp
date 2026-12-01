#!/usr/bin/env python3
"""Rollout-to-Policy Distillation (Expert Iteration / AlphaZero-lite) for native39.

1. Runs fork() MCTS (--lookahead) across diverse training seeds with --telemetry
   so the rollout teacher explores non-default growth actions:
     - EUROPE_BUY:      {0=Artillery, 1=Recruit, 2=Caravel, 3=Save}
     - EXPAND_VS_JOIN:  {0=Join, 1=Expand to 2nd/3rd colony}
     - COMBAT_POSTURE:  {0=Fortify, 1=Sortie, 2=Reinforce}
2. Logs how often multi-step rollouts override the default base policy.
3. Fits L2-regularized logistic policy heads pi_theta(a | phi(s)) weighted by
   rollout advantage margin + game win-speed outcome (via scipy L-BFGS-B).
4. Saves the distilled policy + refreshed value weights into --out and
   benchmarks Before vs After on both Train and Held-Out Validation seeds!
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
from scipy.optimize import minimize

# Reuse helpers from tools/self_improve.py
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from self_improve import (
    N_FEATURES,
    SESSION_RE,
    evaluate_weights,
    fit_value_function,
    fmt_summary,
    load_weights_file,
    score_game,
    write_weights_file,
)


def parse_teacher_telemetry(path: str):
    """Return (states, decisions, game_score, won, turn)."""
    states = []
    decisions = []  # (branch, action_id, margin, feats)
    won = 0
    end_turn = 560
    end_pop = 0
    end_ff = 0
    if not os.path.exists(path):
        return states, decisions, -250.0, 0, end_turn
    with open(path, "r") as fp:
        for line in fp:
            parts = line.strip().split()
            if not parts:
                continue
            if parts[0] == "S" and len(parts) >= 3 + N_FEATURES:
                feats = np.array([float(x) for x in parts[3:3 + N_FEATURES]], dtype=np.float64)
                states.append(feats)
            elif parts[0] == "D" and len(parts) >= 4 + N_FEATURES:
                branch = parts[1]
                act = int(parts[2])
                margin = float(parts[3])
                feats = np.array([float(x) for x in parts[4:4 + N_FEATURES]], dtype=np.float64)
                decisions.append((branch, act, margin, feats))
            elif parts[0] == "T" and len(parts) >= 4 + N_FEATURES:
                end_turn = int(parts[1])
                won = int(parts[3])
                feats = np.array([float(x) for x in parts[4:4 + N_FEATURES]], dtype=np.float64)
                end_pop = int(round(feats[1] * 20.0))
                end_ff = int(round(feats[5] * 12.0))
                states.append(feats)
    return states, decisions, score_game(won, end_turn, end_pop, end_ff), won, end_turn


def run_teacher_seed(args_tuple):
    binary, seed, weights_path, horizon, rollouts, max_turns, timeout_sec, tmpdir = args_tuple
    tpath = os.path.join(tmpdir, f"teacher_{seed}_{time.time_ns()}.txt")
    cmd = [
        binary, "--headless", "--no-audio",
        "--seed", str(seed),
        "--weights", weights_path,
        "--lookahead",
        "--lookahead-horizon", str(horizon),
        "--lookahead-rollouts", str(rollouts),
        "--telemetry", tpath,
        "--max-turns", str(max_turns),
        "--timeout", str(timeout_sec),
    ]
    t0 = time.time()
    proc = subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    dt = time.time() - t0
    m = None
    for line in reversed(proc.stderr.splitlines()):
        m = SESSION_RE.search(line)
        if m:
            break
    yr, tr, won, col, pop, ff = [int(x) for x in m.groups()] if m else (1492, max_turns, 0, 0, 0, 0)
    states, decisions, sc, _, _ = parse_teacher_telemetry(tpath)
    try:
        os.remove(tpath)
    except OSError:
        pass
    return {
        "seed": seed, "year": yr, "turn": tr, "won": won, "col": col, "pop": pop, "ff": ff,
        "score": sc, "elapsed": dt, "states": states, "decisions": decisions,
    }


def fit_softmax_head(X: np.ndarray, y: np.ndarray, sample_w: np.ndarray, n_classes: int, l2: float = 2.0):
    """Fit L2-regularized multiclass logistic regression -> (bias[K], W[K, D], train_acc)."""
    N, D = X.shape
    w_norm = sample_w / (np.mean(sample_w) + 1e-9)

    def loss_and_grad(params):
        P = params.reshape(n_classes, D + 1)
        b = P[:, 0]
        W = P[:, 1:]
        logits = X @ W.T + b[None, :]
        logits -= np.max(logits, axis=1, keepdims=True)
        exp_l = np.exp(logits)
        probs = exp_l / np.sum(exp_l, axis=1, keepdims=True)
        # Negative log-likelihood
        p_true = np.clip(probs[np.arange(N), y], 1e-12, 1.0)
        loss = -np.mean(w_norm * np.log(p_true)) + 0.5 * l2 * np.sum(W * W) / N
        diff = probs.copy()
        diff[np.arange(N), y] -= 1.0
        diff *= (w_norm[:, None] / N)
        grad_b = np.sum(diff, axis=0)
        grad_W = diff.T @ X + (l2 / N) * W
        grad = np.hstack([grad_b[:, None], grad_W]).ravel()
        return float(loss), grad

    p0 = np.zeros(n_classes * (D + 1), dtype=np.float64)
    res = minimize(loss_and_grad, p0, jac=True, method="L-BFGS-B", options={"maxiter": 300})
    P = res.x.reshape(n_classes, D + 1)
    b, W = P[:, 0], P[:, 1:]
    preds = np.argmax(X @ W.T + b[None, :], axis=1)
    acc = float(np.mean(preds == y))
    return b, W, acc


def write_full_weights(path: str, base_w: Dict[str, float], policy: Dict, comment: str) -> None:
    write_weights_file(path, base_w, comment=comment)
    with open(path, "a") as fp:
        fp.write(f"use_learned_policy={1 if policy.get('enabled') else 0}\n")
        if "eu_b" in policy:
            for c in range(4):
                fp.write(f"pi_eu_b{c}={policy['eu_b'][c]:.6f}\n")
                for f in range(N_FEATURES):
                    fp.write(f"pi_eu_w{c}_{f}={policy['eu_w'][c, f]:.6f}\n")
        if "exp_b" in policy:
            fp.write(f"pi_exp_b={policy['exp_b']:.6f}\n")
            for f in range(N_FEATURES):
                fp.write(f"pi_exp_w{f}={policy['exp_w'][f]:.6f}\n")
        if "cbt_b" in policy:
            for c in range(3):
                fp.write(f"pi_cbt_b{c}={policy['cbt_b'][c]:.6f}\n")
                for f in range(N_FEATURES):
                    fp.write(f"pi_cbt_w{c}_{f}={policy['cbt_w'][c, f]:.6f}\n")


def main() -> int:
    ap = argparse.ArgumentParser(description="Distill fork() MCTS rollout decisions into fast base policy")
    ap.add_argument("--binary", default="./out/colonize_native39")
    ap.add_argument("--weights", default="tapes/learned_weights.txt")
    ap.add_argument("--out", default="tapes/learned_weights.txt")
    ap.add_argument("--teacher-seeds", default="1492,1776,42,102,103,104,107,109")
    ap.add_argument("--train-seeds", default="1492,1776,42,101,102,103,104,105,106,107,108,109")
    ap.add_argument("--val-seeds", default="201,202,203,204,205,206,207,208")
    ap.add_argument("--horizon", type=int, default=20)
    ap.add_argument("--rollouts", type=int, default=2)
    ap.add_argument("--teacher-workers", type=int, default=2)
    ap.add_argument("--eval-workers", type=int, default=14)
    ap.add_argument("--max-turns", type=int, default=560)
    ap.add_argument("--timeout", type=int, default=180)
    args = ap.parse_args()

    teacher_seeds = [int(s) for s in args.teacher_seeds.split(",") if s.strip()]
    train_seeds = [int(s) for s in args.train_seeds.split(",") if s.strip()]
    val_seeds = [int(s) for s in args.val_seeds.split(",") if s.strip()]
    base_w = load_weights_file(args.weights)

    print("=== Rollout-to-Policy Distillation (Expert Iteration) ===")
    print(f"Teacher seeds ({len(teacher_seeds)}): {teacher_seeds} (H={args.horizon}, R={args.rollouts})")

    with tempfile.TemporaryDirectory(prefix="n39_distill_") as tmpdir:
        # 1. Baseline fast-policy eval before distillation
        b_train = evaluate_weights(args.binary, base_w, train_seeds, args.eval_workers, args.max_turns, 35, tmpdir, want_telemetry=False)
        b_val = evaluate_weights(args.binary, base_w, val_seeds, args.eval_workers, args.max_turns, 35, tmpdir, want_telemetry=False)
        print("\n[Before Policy Distillation]")
        print("  " + fmt_summary("Train", b_train))
        print("  " + fmt_summary("Held-Out Val", b_val))

        # 2. Run fork() MCTS teacher to collect rollout decisions on non-default actions
        print(f"\n[Running fork() MCTS Teacher across {len(teacher_seeds)} seeds...]")
        t0 = time.time()
        jobs = [
            (args.binary, s, args.weights, args.horizon, args.rollouts, args.max_turns, args.timeout, tmpdir)
            for s in teacher_seeds
        ]
        teacher_res = []
        with concurrent.futures.ThreadPoolExecutor(max_workers=args.teacher_workers) as ex:
            for r in ex.map(run_teacher_seed, jobs):
                teacher_res.append(r)
                tag = "WIN " if r["won"] else ("DEAD" if r["col"] == 0 else "TIME")
                print(f"  teacher seed={r['seed']:4d} [{tag}] Yr={r['year']:4d}(T{r['turn']:3d}) "
                      f"Col={r['col']} Pop={r['pop']:2d} | {len(r['decisions']):3d} rollout decisions ({r['elapsed']:.1f}s)")
        print(f"Teacher collection done in {time.time()-t0:.1f}s.")

        # 3. Bucket decisions by branch type & inspect teacher vs default disagreement!
        buckets: Dict[str, List[Tuple[int, float, np.ndarray, float]]] = {
            "EUROPE_BUY": [],
            "EXPAND_VS_JOIN": [],
            "COMBAT_POSTURE": [],
        }
        for r in teacher_res:
            game_wt = 2.5 if r["won"] else 0.6
            for branch, act, margin, feats in r["decisions"]:
                if branch in buckets:
                    adv_wt = game_wt * (1.0 + min(3.0, max(0.0, margin) / 300.0))
                    buckets[branch].append((act, margin, feats, adv_wt))

        policy: Dict = {"enabled": False}
        for bname, n_cls, names in [
            ("EUROPE_BUY", 4, ["Artillery", "Recruit", "Caravel", "Save"]),
            ("EXPAND_VS_JOIN", 2, ["Join", "Expand"]),
            ("COMBAT_POSTURE", 3, ["Fortify", "Sortie", "Reinforce"]),
        ]:
            rows = buckets[bname]
            print(f"\n  Branch {bname}: {len(rows)} teacher decisions")
            if len(rows) < 6:
                continue
            counts = [sum(1 for a, _, _, _ in rows if a == c) for c in range(n_cls)]
            dist_str = ", ".join(f"{names[c]}={counts[c]}" for c in range(n_cls))
            print(f"    Teacher action distribution: {dist_str}")
            X = np.vstack([f for _, _, f, _ in rows])
            y = np.array([a for a, _, _, _ in rows], dtype=np.int64)
            sw = np.array([w for _, _, _, w in rows], dtype=np.float64)
            b, W, acc = fit_softmax_head(X, y, sw, n_cls, l2=3.0)
            print(f"    Distilled linear softmax head fit accuracy: {acc*100:.1f}%")
            if bname == "EUROPE_BUY":
                policy["eu_b"], policy["eu_w"] = b, W
                policy["enabled"] = True
            elif bname == "EXPAND_VS_JOIN":
                # Binary difference vector (class 1 - class 0)
                policy["exp_b"] = float(b[1] - b[0])
                policy["exp_w"] = W[1] - W[0]
                policy["enabled"] = True
            elif bname == "COMBAT_POSTURE":
                policy["cbt_b"], policy["cbt_w"] = b, W
                policy["enabled"] = True

        # 4. Evaluate distilled fast policy on Train + Held-Out Validation!
        cand_path = os.path.join(tmpdir, "distilled_cand.txt")
        write_full_weights(cand_path, base_w, policy, "Distilled candidate")
        # Evaluate using raw file path directly
        def eval_file(wfile, seeds):
            jobs_e = [
                (args.binary, s, wfile, args.max_turns, 35, False, 20, 2, False, tmpdir)
                for s in seeds
            ]
            from self_improve import run_single_game
            with concurrent.futures.ThreadPoolExecutor(max_workers=args.eval_workers) as ex:
                results = list(ex.map(run_single_game, jobs_e))
            wins = [r for r in results if r["won"]]
            return {
                "results": results,
                "mean_score": float(np.mean([r["score"] for r in results])),
                "wins": len(wins),
                "total": len(results),
                "win_rate": len(wins) / max(1, len(results)),
                "mean_win_turn": float(np.mean([r["turn"] for r in wins])) if wins else float(args.max_turns),
                "mean_win_year": float(np.mean([r["year"] for r in wins])) if wins else 1999.0,
            }

        a_train = eval_file(cand_path, train_seeds)
        a_val = eval_file(cand_path, val_seeds)
        print("\n[After Rollout-to-Policy Distillation (Fast Policy, NO MCTS at runtime!)]")
        print("  " + fmt_summary("Train", a_train))
        print("  " + fmt_summary("Held-Out Val", a_val))

        if a_val["mean_score"] >= b_val["mean_score"] - 5.0 and a_train["mean_score"] >= b_train["mean_score"]:
            comment = (
                f"Rollout-distilled policy + CEM weights\n"
                f"Train: {a_train['wins']}/{a_train['total']} AvgYr={a_train['mean_win_year']:.1f} Score={a_train['mean_score']:+.1f}\n"
                f"Val:   {a_val['wins']}/{a_val['total']} AvgYr={a_val['mean_win_year']:.1f} Score={a_val['mean_score']:+.1f}\n"
            )
            write_full_weights(args.out, base_w, policy, comment)
            print(f"\nPROMOTED distilled policy -> {args.out}")
        else:
            print("\nDistilled policy did not beat baseline on both splits; keeping existing weights.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
