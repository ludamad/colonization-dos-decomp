#!/usr/bin/env python3
"""Hand-initialized 32->48(ReLU)->12 Multi-Head Neural Network & pure-NumPy CPU Adam Trainer
for Sid Meier's Colonization (out/colonize_native39 --mlp FILE).

Architecture:
  Input:  32 normalized game-state features from g_dos_ds
  Hidden: 48 ReLU neurons
            - h[0..23]  hand-crafted Colonization phase/AND-gate neurons (strong Gen-0!)
            - h[24..47] free learnable ReLU neurons (tiny He-scaled init for Adam)
  Output: 12 multi-head outputs
            - out[0]      V(s): win-speed value predictor (target: (1000 - win_turn)/100)
            - out[1..4]   pi_eu(s):   {0=Artillery, 1=Recruit, 2=Caravel, 3=Save}
            - out[5..6]   pi_exp(s):  {0=Join, 1=Expand 2nd/3rd colony}
            - out[7..9]   pi_cbt(s):  {0=Fortify, 1=Sortie, 2=Reinforce}
            - out[10..11] pi_decl(s): {0=Wait, 1=Declare Independence}

Runs 100% on CPU in pure NumPy (~2 seconds per 250-epoch Adam pass) and exports
straight to plain-text N39_MLP_V1 format for ~3 us C99 inference inside native39.
"""
import argparse
import concurrent.futures
import os
import re
import subprocess
import sys
import tempfile
import time
import warnings
from typing import Dict, List, Tuple

import numpy as np

N_IN = 32
N_HID = 48
N_OUT = 12

SESSION_RE = re.compile(
    r"Session finished:\s*Yr=(\d+)\s*\(T(\d+)\)\s*IndepWon=(\d+)\s*Col=(\d+)\s*Pop=(\d+)\s*FF=(\d+)"
)

# Feature index constants (matching n39_extract_features32 in dos_native39_mcts.c)
F_TURN       = 0   # turn / 300
F_POP        = 1   # total_pop / 20
F_COLS       = 2   # my_cols / 5
F_MIL        = 3   # my_mil / 16
F_ART        = 4   # my_art / 12
F_FATHERS    = 5   # fathers / 12
F_REBEL      = 6   # rebel_pct / 100
F_GOLD       = 7   # gold / 5000
F_FORTS      = 8   # fort_cnt / 3
F_STOCKADES  = 9   # stockade_cnt / 3
F_ENEMIES    = 10  # enemies_near_cols / 10
F_REF_RES    = 11  # ref_reserves / 30
F_REF_MAP    = 12  # ref_map_units / 15
F_INDEP_WAR  = 13  # indep_war (0/1)
F_TH_WORK    = 14  # th_workers / 6
F_CARP_WORK  = 15  # carp_workers / 4
F_BELL_PROD  = 16  # bell_prod / 10
F_SHIPS      = 17  # ships / 4
F_AT_COL_MIL = 18  # at_col_mil / 12
F_FORCE_RAT  = 19  # my_mil / (ref_res + ref_map)
F_TAX        = 20  # tax_rate / 100
F_DOCK       = 21  # dock_cnt / 5
F_ART_COST   = 22  # art_cost / 1500
F_REC_COST   = 23  # rec_cost / 500
F_FOOD       = 24  # total_food / 400
F_LUMBER     = 25  # total_lumber / 200
F_SELLABLE   = 26  # total_sellable / 400
F_PRIM_POP   = 27  # prim_pop / 12
F_PRIM_FORT  = 28  # prim_has_fort (0/1)
F_PRIM_STOCK = 29  # prim_has_stockade (0/1)
F_REBEL_RDY  = 30  # !indep_war && rebel >= 50 (0/1)
F_NAT_WARS   = 31  # native_wars / 4


def build_hand_init_mlp(seed: int = 1492, value_blend: float = 0.35) -> Dict[str, np.ndarray]:
    """Hand-craft interpretable ReLU AND-gate & phase-detector weights for h[0..23],
    plus 24 small random capacity neurons h[24..47] for Adam to specialize from data."""
    rng = np.random.default_rng(seed)
    W1 = np.zeros((N_HID, N_IN), dtype=np.float64)
    b1 = np.zeros(N_HID, dtype=np.float64)
    W2 = np.zeros((N_OUT, N_HID), dtype=np.float64)
    b2 = np.zeros(N_OUT, dtype=np.float64)

    # ── Hand-crafted hidden neurons h[0..23] ────────────────────────────────
    # h[0]: Early game detector (turn < 150)
    W1[0, F_TURN] = -1.5; b1[0] = 0.75
    # h[1]: Mid/Late game detector (turn > 120)
    W1[1, F_TURN] = 1.5; b1[1] = -0.60

    # h[2]: Declare Gate A — Fort + >=6 defenders (at_col_mil/12 >= 0.50) + rebel_ready
    W1[2, F_REBEL_RDY] = 2.0; W1[2, F_PRIM_FORT] = 2.0; W1[2, F_AT_COL_MIL] = 4.0; b1[2] = -5.50
    # h[3]: Declare Gate B — Stockade + >=7 defenders (0.583) + rebel_ready
    W1[3, F_REBEL_RDY] = 2.0; W1[3, F_PRIM_STOCK] = 2.0; W1[3, F_AT_COL_MIL] = 4.0; b1[3] = -5.85
    # h[4]: Declare Gate C — Open colony + >=8 defenders (0.667) + rebel_ready
    W1[4, F_REBEL_RDY] = 2.0; W1[4, F_AT_COL_MIL] = 4.0; b1[4] = -4.20
    # h[5]: Declare Gate D — Post-1660 (turn/300 >= 0.65) + >=5 defenders (0.417) + rebel_ready
    W1[5, F_REBEL_RDY] = 2.0; W1[5, F_TURN] = 2.0; W1[5, F_AT_COL_MIL] = 3.0; b1[5] = -4.45
    # h[6]: Declare Gate E — Late force declare (post-1710, turn/300 >= 0.78) + rebel_ready
    W1[6, F_REBEL_RDY] = 2.0; W1[6, F_TURN] = 2.5; b1[6] = -3.85
    # h[7]: Too-weak garrison guard (at_col_mil < 5 -> strong Wait!)
    W1[7, F_AT_COL_MIL] = -4.0; b1[7] = 1.65

    # h[8]: Need Artillery (art < 12 and have gold)
    W1[8, F_ART] = -1.6; W1[8, F_GOLD] = 0.8; b1[8] = 1.85
    # h[9]: Cheap Recruit opportunity (rec_cost < 140g and already have >=4 Artillery)
    W1[9, F_REC_COST] = -2.5; W1[9, F_ART] = 2.2; W1[9, F_DOCK] = -0.8; b1[9] = 0.15
    # h[10]: Buy 2nd Caravel (only 1 ship, gold >= 1200, >=5 Art)
    W1[10, F_SHIPS] = -2.0; W1[10, F_GOLD] = 1.5; W1[10, F_ART] = 1.0; b1[10] = -0.45
    # h[11]: Save Gold (high art cost + already >=9 Art + low gold)
    W1[11, F_ART_COST] = 1.5; W1[11, F_ART] = 1.2; W1[11, F_GOLD] = -1.0; b1[11] = -1.55

    # h[12]: Expand to 2nd colony (peace, prim_pop >= 6, cols == 1, art >= 4)
    W1[12, F_PRIM_POP] = 2.5; W1[12, F_COLS] = -2.5; W1[12, F_ART] = 1.2; W1[12, F_INDEP_WAR] = -3.0; b1[12] = -0.95
    # h[13]: Stay & Join (low pop or at war or already >=2 colonies)
    W1[13, F_PRIM_POP] = -2.0; W1[13, F_COLS] = 1.5; W1[13, F_INDEP_WAR] = 2.0; b1[13] = 0.90

    # h[14]: War Sortie Ready (war + strong garrison >= 4, OR REF reserves drained to 0!)
    W1[14, F_INDEP_WAR] = 1.8; W1[14, F_AT_COL_MIL] = 2.2; W1[14, F_REF_RES] = -2.5; b1[14] = -1.10
    # h[15]: War Under Siege (war + low defenders < 4 AND REF reserves still arriving -> Fortify!)
    W1[15, F_INDEP_WAR] = 1.5; W1[15, F_AT_COL_MIL] = -3.0; W1[15, F_REF_RES] = 1.5; b1[15] = -0.75
    # h[16]: War Reinforce (war + >=2 colonies + enemies near)
    W1[16, F_INDEP_WAR] = 1.2; W1[16, F_COLS] = 1.5; W1[16, F_ENEMIES] = 1.5; b1[16] = -1.65

    # h[17..23]: Clean Value-Head Strategic Feature Pass-Throughs
    W1[17, F_BELL_PROD] = 1.0; W1[17, F_TH_WORK] = 0.8
    W1[18, F_ART] = 1.0; W1[18, F_AT_COL_MIL] = 0.8
    W1[19, F_COLS] = 1.0; W1[19, F_FORTS] = 0.8; W1[19, F_STOCKADES] = 0.4
    W1[20, F_REF_RES] = 1.0; W1[20, F_REF_MAP] = 1.0
    W1[21, F_TURN] = 1.0
    W1[22, F_ENEMIES] = 1.0; W1[22, F_NAT_WARS] = 0.5
    W1[23, F_FORCE_RAT] = 1.0; W1[23, F_REBEL] = 0.5

    # ── Output heads (W2, b2) ───────────────────────────────────────────────
    # out[0] = Value V(s) (scaled in units of ~[-2.5 .. +8.5], C multiplies by 10 -> *100? Wait: C does out[0]*10.0)
    # So target for V(s) is game_score directly (~[-250 .. +800]), scaled by /100 inside training -> out[0] * 100 in train!
    # Wait: C does `out[0] * 10.0`, so if out[0] predicts `game_score / 1.0` (~[-250..+800]), out[0]*10 = [-2500..+8000] matching heuristic scale!
    b2[0] = 50.0
    W2[0, 17] = 180.0   # bell_prod + th_workers
    W2[0, 18] = 160.0   # art + at_col_mil
    W2[0, 19] = 120.0   # cols + forts
    W2[0, 20] = -220.0  # ref_res + ref_map
    W2[0, 21] = -150.0  # turn speed pressure!
    W2[0, 22] = -90.0   # enemies + native wars
    W2[0, 23] = 110.0   # force ratio + rebel %

    # out[1..4] = pi_eu: {0=Artillery, 1=Recruit, 2=Caravel, 3=Save}
    # When gold < art_cost (can_art=0), Save (b2[4]=+0.45) beats Recruit (b2[2]=-0.60)
    # so we save up for Artillery #3..#8 instead of draining gold on cheap immigrants!
    b2[1] = 1.20; W2[1, 8] = 2.0; W2[1, 1] = 0.4
    b2[2] = -0.60; W2[2, 9] = 2.2; W2[2, 0] = 0.2
    b2[3] = -0.80; W2[3, 10] = 2.2; W2[3, 0] = 0.2
    b2[4] = 0.45; W2[4, 11] = 2.0

    # out[5..6] = pi_exp: {0=Join, 1=Expand}
    b2[5] = 0.50; W2[5, 13] = 1.8
    b2[6] = -0.40; W2[6, 12] = 2.2

    # out[7..9] = pi_cbt: {0=Balanced (smart defend+counterattack), 1=Fortify, 2=Sortie}
    b2[7] = 0.80; W2[7, 16] = 1.0
    b2[8] = -0.20; W2[8, 15] = 2.0
    b2[9] = -0.30; W2[9, 14] = 2.0

    # out[10..11] = pi_decl: {0=Wait, 1=Declare}
    b2[10] = 0.35; W2[10, 7] = 4.0
    b2[11] = -0.35; W2[11, 2] = 6.0; W2[11, 3] = 6.0; W2[11, 4] = 6.0; W2[11, 5] = 6.0; W2[11, 6] = 6.0

    # ── Free learnable capacity neurons h[24..47] (tiny symmetry-breaking init) ──
    W1[24:, :] = rng.normal(0.0, 0.08, size=(N_HID - 24, N_IN))
    b1[24:] = rng.normal(0.0, 0.02, size=(N_HID - 24,))
    W2[:, 24:] = rng.normal(0.0, 0.02, size=(N_OUT, N_HID - 24))
    # Slightly larger scale for value head capacity
    W2[0, 24:] = rng.normal(0.0, 0.5, size=(N_HID - 24,))

    return {"W1": W1, "b1": b1, "W2": W2, "b2": b2, "value_blend": np.array([value_blend])}


def save_mlp(path: str, mlp: Dict[str, np.ndarray], comment: str = "") -> None:
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    with open(path, "w") as fp:
        fp.write("# Sid Meier's Colonization native39 32->48(ReLU)->12 Multi-Head MLP\n")
        if comment:
            for line in comment.strip().splitlines():
                fp.write(f"# {line}\n")
        blend = float(mlp["value_blend"][0])
        fp.write(f"N39_MLP_V1 {N_IN} {N_HID} {N_OUT} {blend:.4f}\n")
        for row in mlp["W1"]:
            fp.write(" ".join(f"{v:.6f}" for v in row) + "\n")
        fp.write(" ".join(f"{v:.6f}" for v in mlp["b1"]) + "\n")
        for row in mlp["W2"]:
            fp.write(" ".join(f"{v:.6f}" for v in row) + "\n")
        fp.write(" ".join(f"{v:.6f}" for v in mlp["b2"]) + "\n")


def load_mlp(path: str) -> Dict[str, np.ndarray]:
    nums: List[float] = []
    blend = 0.35
    with open(path, "r") as fp:
        hdr_done = False
        for line in fp:
            s = line.strip()
            if not s or s.startswith("#"):
                continue
            if not hdr_done:
                parts = s.split()
                assert parts[0] == "N39_MLP_V1" and int(parts[1]) == N_IN and int(parts[2]) == N_HID and int(parts[3]) == N_OUT
                blend = float(parts[4])
                hdr_done = True
            else:
                nums.extend(float(x) for x in s.split())
    idx = 0
    W1 = np.array(nums[idx:idx + N_HID * N_IN], dtype=np.float64).reshape(N_HID, N_IN); idx += N_HID * N_IN
    b1 = np.array(nums[idx:idx + N_HID], dtype=np.float64); idx += N_HID
    W2 = np.array(nums[idx:idx + N_OUT * N_HID], dtype=np.float64).reshape(N_OUT, N_HID); idx += N_OUT * N_HID
    b2 = np.array(nums[idx:idx + N_OUT], dtype=np.float64)
    return {"W1": W1, "b1": b1, "W2": W2, "b2": b2, "value_blend": np.array([blend])}


def score_game(won: int, turn: int, pop: int, ff: int) -> float:
    return (1000.0 - float(turn)) if won else (-250.0 + 8.0 * float(ff) + 4.0 * float(pop))


def parse_telem32(path: str):
    states, decisions = [], []
    won, end_turn, end_pop, end_ff = 0, 560, 0, 0
    if not os.path.exists(path):
        return states, decisions, -250.0, 0
    with open(path, "r") as fp:
        for line in fp:
            p = line.strip().split()
            if not p:
                continue
            if p[0] == "S" and len(p) >= 3 + N_IN:
                states.append(np.array([float(x) for x in p[3:3 + N_IN]], dtype=np.float64))
            elif p[0] == "D" and len(p) >= 4 + N_IN:
                decisions.append((p[1], int(p[2]), float(p[3]),
                                  np.array([float(x) for x in p[4:4 + N_IN]], dtype=np.float64)))
            elif p[0] == "T" and len(p) >= 4 + N_IN:
                end_turn = int(p[1]); won = int(p[3])
                f = np.array([float(x) for x in p[4:4 + N_IN]], dtype=np.float64)
                end_pop = int(round(f[F_POP] * 20.0)); end_ff = int(round(f[F_FATHERS] * 12.0))
                states.append(f)
    return states, decisions, score_game(won, end_turn, end_pop, end_ff), won


def run_game(args_tuple):
    binary, seed, mlp_path, use_lookahead, horizon, rollouts, max_turns, timeout_sec, want_telem, tmpdir = args_tuple
    tpath = os.path.join(tmpdir, f"mlp_{seed}_{time.time_ns()}.txt") if want_telem else None
    cmd = [
        binary, "--headless", "--no-audio",
        "--seed", str(seed),
        "--mlp", mlp_path,
        "--autoplay",
        "--max-turns", str(max_turns),
        "--timeout", str(timeout_sec),
    ]
    if tpath:
        cmd += ["--telemetry", tpath]
    if use_lookahead:
        cmd += ["--lookahead", "--lookahead-horizon", str(horizon), "--lookahead-rollouts", str(rollouts)]
    t0 = time.time()
    proc = subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    dt = time.time() - t0
    m = None
    for line in reversed(proc.stderr.splitlines()):
        m = SESSION_RE.search(line)
        if m:
            break
    yr, tr, won, col, pop, ff = [int(x) for x in m.groups()] if m else (1492, max_turns, 0, 0, 0, 0)
    if m is None:
        tail = " | ".join(proc.stderr.splitlines()[-3:])
        print(f"  [WARN] seed={seed} rc={proc.returncode} no Session finished ({dt:.1f}s): {tail}", flush=True)
    states, decisions = [], []
    if tpath:
        states, decisions, _, _ = parse_telem32(tpath)
        try:
            os.remove(tpath)
        except OSError:
            pass
    return {
        "seed": seed, "year": yr, "turn": tr, "won": won, "col": col, "pop": pop, "ff": ff,
        "score": score_game(won, tr, pop, ff), "elapsed": dt, "states": states, "decisions": decisions,
    }


def eval_mlp(binary: str, mlp_path: str, seeds: List[int], workers: int, max_turns: int, timeout_sec: int,
             tmpdir: str, want_telem: bool = False):
    jobs = [(binary, s, mlp_path, False, 20, 2, max_turns, timeout_sec, want_telem, tmpdir) for s in seeds]
    with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as ex:
        res = list(ex.map(run_game, jobs))
    wins = [r for r in res if r["won"]]
    return {
        "results": res,
        "wins": len(wins),
        "total": len(res),
        "win_rate": len(wins) / max(1, len(res)),
        "mean_win_year": float(np.mean([r["year"] for r in wins])) if wins else 1999.0,
        "mean_win_turn": float(np.mean([r["turn"] for r in wins])) if wins else float(max_turns),
        "mean_score": float(np.mean([r["score"] for r in res])),
    }


def fmt_ev(label: str, ev: Dict) -> str:
    return (
        f"{label:14s} | Wins={ev['wins']:2d}/{ev['total']:2d} ({ev['win_rate']*100:5.1f}%) "
        f"| AvgWinYr={ev['mean_win_year']:6.1f} (T{ev['mean_win_turn']:5.1f}) "
        f"| Score={ev['mean_score']:+7.1f}"
    )


def train_mlp_adam(
    init_mlp: Dict[str, np.ndarray],
    val_X: np.ndarray,
    val_y: np.ndarray,
    val_w: np.ndarray,
    policy_buckets: Dict[str, Tuple[np.ndarray, np.ndarray, np.ndarray]],
    epochs: int = 220,
    lr: float = 0.008,
    weight_decay: float = 1e-3,
    anchor_reg: float = 2e-3,
) -> Tuple[Dict[str, np.ndarray], Dict[str, float]]:
    """Exact pure-NumPy backpropagation + Adam optimizer for the 32->48(ReLU)->12 MLP.
    Trains Value head (Huber/MSE on win-speed) + all 4 Policy heads (cross-entropy) jointly!"""
    W1 = init_mlp["W1"].copy()
    b1 = init_mlp["b1"].copy()
    W2 = init_mlp["W2"].copy()
    b2 = init_mlp["b2"].copy()
    W1_0, b1_0, W2_0, b2_0 = init_mlp["W1"], init_mlp["b1"], init_mlp["W2"], init_mlp["b2"]

    # Mask out raw F_INDEP_WAR in value-only training inputs? No — MLP has non-linear ReLUs,
    # and we train jointly with policy heads so it learns real war-readiness features!
    # Normalize value targets by /100 for well-conditioned Adam gradients (rescaled back at save).
    v_scale = 100.0
    W2[0, :] /= v_scale
    b2[0] /= v_scale
    W2_0_s = W2_0.copy(); W2_0_s[0, :] /= v_scale
    b2_0_s = b2_0.copy(); b2_0_s[0] /= v_scale

    val_y_s = val_y / v_scale
    val_w_n = val_w / (np.mean(val_w) + 1e-9)

    params = [W1, b1, W2, b2]
    m_adam = [np.zeros_like(p) for p in params]
    v_adam = [np.zeros_like(p) for p in params]
    beta1, beta2, eps = 0.9, 0.999, 1e-8

    head_slices = {
        "EUROPE_BUY":     (1, 5),
        "EXPAND_VS_JOIN": (5, 7),
        "COMBAT_POSTURE": (7, 10),
        "DECLARE_INDEP":  (10, 12),
    }

    with warnings.catch_warnings():
        warnings.simplefilter("ignore", RuntimeWarning)
        for ep in range(1, epochs + 1):
            gW1 = np.zeros_like(W1); gb1 = np.zeros_like(b1)
            gW2 = np.zeros_like(W2); gb2 = np.zeros_like(b2)

            # 1. Value head batch gradient (MSE on win-speed / 100)
            # Zero out Value gradients into hand-crafted policy-only gates h[0..16] so Value MSE
            # cannot clobber the calibrated Declare/Europe/Combat ReLU thresholds!
            if len(val_X) > 0:
                Z1 = val_X @ W1.T + b1[None, :]
                H = np.maximum(0.0, Z1)
                v_pred = H @ W2[0, :] + b2[0]
                err = (v_pred - val_y_s) * val_w_n / len(val_X)  # (N,)
                gW2[0, :] += err @ H
                gb2[0] += float(np.sum(err))
                dH = err[:, None] * W2[0:1, :]
                dH[:, :17] = 0.0
                dZ1 = dH * (Z1 > 0.0)
                gW1 += dZ1.T @ val_X
                gb1 += np.sum(dZ1, axis=0)

            # 2. Policy heads cross-entropy gradients (class-balanced + legal-action masked!)
            for bname, (c0, c1) in head_slices.items():
                if bname not in policy_buckets:
                    continue
                Xp, yp, wp = policy_buckets[bname]
                n_cls = c1 - c0
                if len(Xp) == 0:
                    continue
                # Inverse-frequency class weighting so rare positive actions (e.g. Declare!)
                # cannot be drowned out by frequent Wait decisions!
                counts = np.bincount(yp, minlength=n_cls).astype(np.float64)
                present = np.sum(counts > 0)
                if present < 2:
                    continue  # Need >=2 classes observed to train a classifier head
                inv_freq = np.where(counts > 0, len(yp) / (present * np.maximum(1.0, counts)), 0.0)
                wp_bal = wp * inv_freq[yp]
                wp_n = wp_bal / (np.mean(wp_bal) + 1e-9)
                Z1 = Xp @ W1.T + b1[None, :]
                H = np.maximum(0.0, Z1)
                logits = H @ W2[c0:c1, :].T + b2[None, c0:c1]
                # Mask unaffordable actions in EUROPE_BUY so we never penalize Artillery when gold < art_cost!
                if bname == "EUROPE_BUY":
                    gold_v = Xp[:, F_GOLD] * 5000.0
                    art_c = Xp[:, F_ART_COST] * 1500.0
                    rec_c = Xp[:, F_REC_COST] * 500.0
                    mask = np.ones_like(logits, dtype=bool)
                    mask[:, 0] = (gold_v >= art_c) | (yp == 0)
                    mask[:, 1] = (gold_v >= rec_c) | (yp == 1)
                    mask[:, 2] = (gold_v >= 1000.0) | (yp == 2)
                    logits = np.where(mask, logits, -1e9)
                logits -= np.max(logits, axis=1, keepdims=True)
                exp_l = np.exp(logits)
                probs = exp_l / np.sum(exp_l, axis=1, keepdims=True)
                dlog = probs.copy()
                dlog[np.arange(len(Xp)), yp] -= 1.0
                # Scale policy loss relative to value loss
                dlog *= (0.4 * wp_n[:, None] / len(Xp))
                gW2[c0:c1, :] += dlog.T @ H
                gb2[c0:c1] += np.sum(dlog, axis=0)
                dH = dlog @ W2[c0:c1, :]
                dZ1 = dH * (Z1 > 0.0)
                gW1 += dZ1.T @ Xp
                gb1 += np.sum(dZ1, axis=0)

            # 3. Gentle L2 + anchor regularization toward hand-crafted prior
            gW1 += weight_decay * W1 + anchor_reg * (W1 - W1_0)
            gb1 += anchor_reg * (b1 - b1_0)
            gW2 += weight_decay * W2 + anchor_reg * (W2 - W2_0_s)
            gb2 += anchor_reg * (b2 - b2_0_s)

            # Cosine learning-rate schedule
            lr_t = lr * (0.15 + 0.85 * 0.5 * (1.0 + np.cos(np.pi * ep / epochs)))
            grads = [gW1, gb1, gW2, gb2]
            for idx, (p, g) in enumerate(zip(params, grads)):
                np.clip(g, -5.0, 5.0, out=g)
                m_adam[idx] = beta1 * m_adam[idx] + (1.0 - beta1) * g
                v_adam[idx] = beta2 * v_adam[idx] + (1.0 - beta2) * (g * g)
                m_hat = m_adam[idx] / (1.0 - beta1 ** ep)
                v_hat = v_adam[idx] / (1.0 - beta2 ** ep)
                p -= lr_t * m_hat / (np.sqrt(v_hat) + eps)

        # Compute final fit metrics
        metrics: Dict[str, float] = {}
        if len(val_X) > 0:
            H = np.maximum(0.0, val_X @ W1.T + b1[None, :])
            v_pred = H @ W2[0, :] + b2[0]
            ss_res = float(np.sum(val_w_n * (val_y_s - v_pred) ** 2))
            y_bar = float(np.sum(val_w_n * val_y_s) / np.sum(val_w_n))
            ss_tot = float(np.sum(val_w_n * (val_y_s - y_bar) ** 2)) + 1e-9
            metrics["value_r2"] = 1.0 - ss_res / ss_tot
        for bname, (c0, c1) in head_slices.items():
            if bname in policy_buckets and len(policy_buckets[bname][0]) > 0:
                Xp, yp, _ = policy_buckets[bname]
                H = np.maximum(0.0, Xp @ W1.T + b1[None, :])
                logits = H @ W2[c0:c1, :].T + b2[None, c0:c1]
                metrics[f"acc_{bname}"] = float(np.mean(np.argmax(logits, axis=1) == yp))

    # Rescale value head back to score units
    W2[0, :] *= v_scale
    b2[0] *= v_scale
    return {"W1": W1, "b1": b1, "W2": W2, "b2": b2, "value_blend": init_mlp["value_blend"].copy()}, metrics


def main() -> int:
    ap = argparse.ArgumentParser(description="Build & train 32->48(ReLU)->12 Multi-Head MLP on CPU")
    ap.add_argument("--binary", default="./out/colonize_native39")
    ap.add_argument("--init-out", default="tapes/policy_mlp_init.txt")
    ap.add_argument("--out", default="tapes/policy_mlp.txt")
    ap.add_argument("--rounds", type=int, default=2, help="Expert Iteration rounds (rollouts -> Adam -> eval)")
    ap.add_argument("--teacher-seeds", default="1492,1776,42,102,103,104,107,109")
    ap.add_argument("--train-seeds", default="1492,1776,42,101,102,103,104,105,106,107,108,109")
    ap.add_argument("--val-seeds", default="201,202,203,204,205,206,207,208")
    ap.add_argument("--horizon", type=int, default=20)
    ap.add_argument("--rollouts", type=int, default=2)
    ap.add_argument("--teacher-workers", type=int, default=3)
    ap.add_argument("--eval-workers", type=int, default=14)
    ap.add_argument("--max-turns", type=int, default=560)
    ap.add_argument("--timeout", type=int, default=150)
    ap.add_argument("--epochs", type=int, default=250)
    ap.add_argument("--init-only", action="store_true", help="Only write & benchmark hand-crafted init MLP")
    args = ap.parse_args()

    teacher_seeds = [int(s) for s in args.teacher_seeds.split(",") if s.strip()]
    train_seeds = [int(s) for s in args.train_seeds.split(",") if s.strip()]
    val_seeds = [int(s) for s in args.val_seeds.split(",") if s.strip()]

    print("=== Colonization 32->48(ReLU)->12 Multi-Head Neural Net (Pure-NumPy CPU) ===")
    mlp_init = build_hand_init_mlp(seed=1492, value_blend=0.35)
    save_mlp(args.init_out, mlp_init, "Hand-crafted initial 32->48(ReLU)->12 weights")
    print(f"Wrote hand-crafted initial MLP ({N_IN}->{N_HID}->{N_OUT}, {N_IN*N_HID+N_HID+N_HID*N_OUT+N_OUT} params) -> {args.init_out}")

    with tempfile.TemporaryDirectory(prefix="n39_mlp_") as tmpdir:
        # Benchmark Hand-Crafted Init MLP on Train + Held-Out Validation!
        t0 = time.time()
        ev0_tr = eval_mlp(args.binary, args.init_out, train_seeds, args.eval_workers, args.max_turns, 90, tmpdir, want_telem=True)
        ev0_va = eval_mlp(args.binary, args.init_out, val_seeds, args.eval_workers, args.max_turns, 90, tmpdir, want_telem=False)
        print(f"\n[Hand-Crafted Init MLP | {time.time()-t0:.1f}s]")
        print("  " + fmt_ev("Train", ev0_tr))
        print("  " + fmt_ev("Held-Out Val", ev0_va))

        if args.init_only:
            return 0

        best_mlp = mlp_init
        best_tr, best_va = ev0_tr, ev0_va
        save_mlp(args.out, best_mlp, f"Hand-init baseline\nTrain: {fmt_ev('Train', best_tr)}\nVal:   {fmt_ev('Val', best_va)}")

        # Accumulate replay buffer across Expert Iteration rounds
        buf_X: List[np.ndarray] = []
        buf_y: List[float] = []
        buf_w: List[float] = []
        dec_buf: Dict[str, List[Tuple[np.ndarray, int, float]]] = {
            "EUROPE_BUY": [], "EXPAND_VS_JOIN": [], "COMBAT_POSTURE": [], "DECLARE_INDEP": [],
        }

        def ingest_results(results: List[Dict], teacher_bonus: float = 1.0):
            for r in results:
                wt = (2.2 if r["won"] else 0.8) * teacher_bonus
                for st in r["states"]:
                    buf_X.append(st); buf_y.append(r["score"]); buf_w.append(wt)
                # Train policy heads ONLY from winning teacher rollouts so timeouts/deaths
                # never teach the policy to stop declaring Independence or stop buying Artillery!
                if r["won"]:
                    for bname, act, margin, feats in r["decisions"]:
                        if bname in dec_buf:
                            dw = (1.0 + min(3.0, max(0.0, margin) / 300.0)) * teacher_bonus
                            dec_buf[bname].append((feats, act, dw))

        ingest_results(ev0_tr["results"], teacher_bonus=1.0)

        for rnd in range(1, args.rounds + 1):
            rt0 = time.time()
            cur_path = os.path.join(tmpdir, f"cur_r{rnd}.txt")
            save_mlp(cur_path, best_mlp)

            print(f"\n[Round {rnd}/{args.rounds}] Running fork() MCTS Teacher on {len(teacher_seeds)} seeds (H={args.horizon}, R={args.rollouts})...")
            jobs = [
                (args.binary, s, cur_path, True, args.horizon, args.rollouts, args.max_turns, args.timeout, True, tmpdir)
                for s in teacher_seeds
            ]
            t_res = []
            with concurrent.futures.ThreadPoolExecutor(max_workers=args.teacher_workers) as ex:
                for r in ex.map(run_game, jobs):
                    t_res.append(r)
                    tag = "WIN " if r["won"] else ("DEAD" if r["col"] == 0 else "TIME")
                    print(f"  teacher seed={r['seed']:4d} [{tag}] Yr={r['year']:4d}(T{r['turn']:3d}) "
                          f"Col={r['col']} Pop={r['pop']:2d} | {len(r['decisions']):3d} decisions ({r['elapsed']:.1f}s)")
            ingest_results(t_res, teacher_bonus=1.5)

            # Prepare numpy batches for pure-CPU Adam
            val_X = np.vstack(buf_X)
            val_y = np.array(buf_y, dtype=np.float64)
            val_w = np.array(buf_w, dtype=np.float64)
            p_buckets = {}
            for bname, rows in dec_buf.items():
                if rows:
                    p_buckets[bname] = (
                        np.vstack([x for x, _, _ in rows]),
                        np.array([y for _, y, _ in rows], dtype=np.int64),
                        np.array([w for _, _, w in rows], dtype=np.float64),
                    )
                    print(f"  Dataset {bname:15s}: {len(rows):4d} rollout decisions")

            # Train 2 CPU Adam candidates (conservative vs expressive) in <0.3s total!
            # Select strictly on Train score (never peek at Held-Out Val for selection).
            candidates = [
                ("conservative", 150, 0.002, 1e-3, 5.0e-2),
                ("balanced",     220, 0.004, 1e-3, 2.0e-2),
            ]
            best_cand_tuple = None
            for cname, ep, lr_c, wd_c, anc_c in candidates:
                t_tr0 = time.time()
                cand_mlp, metrics = train_mlp_adam(
                    best_mlp, val_X, val_y, val_w, p_buckets,
                    epochs=ep, lr=lr_c, weight_decay=wd_c, anchor_reg=anc_c,
                )
                m_str = " | ".join(f"{k}={v:.3f}" for k, v in metrics.items())
                print(f"  Adam [{cname:12s}] on {len(val_X)} states in {time.time()-t_tr0:.2f}s | {m_str}")
                cand_path = os.path.join(tmpdir, f"cand_r{rnd}_{cname}.txt")
                save_mlp(cand_path, cand_mlp)
                c_tr = eval_mlp(args.binary, cand_path, train_seeds, args.eval_workers, args.max_turns, 90, tmpdir, want_telem=True)
                print(f"    -> {fmt_ev('Train(' + cname[:4] + ')', c_tr)}")
                ingest_results(c_tr["results"], teacher_bonus=0.8)
                if best_cand_tuple is None or c_tr["mean_score"] > best_cand_tuple[2]["mean_score"]:
                    best_cand_tuple = (cname, cand_mlp, c_tr, cand_path, m_str)

            cname, cand_mlp, c_tr, cand_path, m_str = best_cand_tuple
            c_va = eval_mlp(args.binary, cand_path, val_seeds, args.eval_workers, args.max_turns, 90, tmpdir, want_telem=False)

            print(f"[Round {rnd} Result (picked '{cname}' on Train) | {time.time()-rt0:.1f}s]")
            print("  " + fmt_ev("Train", c_tr))
            print("  " + fmt_ev("Held-Out Val", c_va))

            # Promote if Train improves AND Held-Out Val doesn't regress
            if c_tr["mean_score"] > best_tr["mean_score"] and c_va["wins"] >= best_va["wins"]:
                best_mlp, best_tr, best_va = cand_mlp, c_tr, c_va
                save_mlp(
                    args.out, best_mlp,
                    f"Trained 32->48(ReLU)->12 MLP (Round {rnd} {cname}, {len(val_X)} states, {m_str})\n"
                    f"Train: {fmt_ev('Train', best_tr)}\nVal:   {fmt_ev('Val', best_va)}"
                )
                print(f"  >>> PROMOTED Round {rnd} ({cname}) MLP -> {args.out}!")
            else:
                print(f"  (Kept previous best MLP: Train {best_tr['wins']}/{best_tr['total']} Score={best_tr['mean_score']:+.1f}, Val {best_va['wins']}/{best_va['total']} Score={best_va['mean_score']:+.1f})")

        print(f"\n=== Final MLP Champion ({args.out}) ===")
        print("  " + fmt_ev("Train", best_tr))
        print("  " + fmt_ev("Held-Out Val", best_va))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
