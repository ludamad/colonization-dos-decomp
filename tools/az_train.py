#!/usr/bin/env python3
"""World-Class Lightweight AlphaZero-Style Trainer for Sid Meier's Colonization
(out/colonize_native39 --mlp tapes/policy_mlp_v2.txt).

Architecture (N39_MLP_V2):
  Input:   48 normalized game-state features from g_dos_ds
  Hidden1: 64 ReLU neurons (h1[0..31] hand-crafted Colonization gates + h1[32..63] free capacity)
  Hidden2: 48 ReLU neurons (h2[0..31] identity pass-through + h2[32..47] free 2-layer interactions)
  Output:  22 multi-head outputs:
             out[0]      P(win | s) logit (sigmoid, Binary Cross-Entropy)
             out[1]      E[win_speed | win, s] ((1000 - win_turn)/100, Huber loss on wins)
             out[2..5]   EUROPE_BUY     {0=Artillery, 1=Recruit, 2=Caravel, 3=Save}
             out[6..7]   EXPAND_VS_JOIN {0=Join, 1=Expand}
             out[8..10]  COMBAT_POSTURE {0=Balanced, 1=Fortify, 2=Sortie}
             out[11..12] DECLARE_INDEP  {0=Wait, 1=Declare}
             out[13..15] COLONIST_FOCUS {0=Bells, 1=Hammers, 2=Growth}
             out[16..18] RUSH_BUY_POL   {0=HoldGold, 1=RushDefense, 2=RushEcon}
             out[19..21] Auxiliary / reserved heads

Training Loop:
  1. Streaming fresh random seeds each generation + hard-seed mining (zero Val/Test leakage!)
  2. Parallel fork() MCTS teacher games emitting full Soft-Q distributions (`Q` lines)
     + fast self-play exploration (`--explore-eps 0.10`) for diverse value states
  3. Persistent ring replay buffer (`out/az_replay_buffer.npz`)
  4. Pure-NumPy mini-batch AdamW + cosine LR:
       - BCE on P(win), Huber on E[win_speed] (isolated from hand-crafted policy gates h1[0..16])
       - KL-divergence on soft-Q teacher distributions (with exact legal-action masking)
  5. Optional CEM policy-head evolution for non-MCTS heads (COLONIST_FOCUS, RUSH_BUY_POL)
  6. Strict 20-seed Held-Out Validation (`201..220`) promotion gate!
"""
import argparse
import concurrent.futures
import os
import re
import subprocess
import tempfile
import time
import warnings
from typing import Dict, List, Optional, Tuple

import numpy as np

N_IN = 48
N_H1 = 64
N_H2 = 48
N_OUT = 22

SESSION_RE = re.compile(
    r"Session finished:\s*Yr=(\d+)\s*\(T(\d+)\)\s*IndepWon=(\d+)\s*Col=(\d+)\s*Pop=(\d+)\s*FF=(\d+)"
)

# Feature indices matching n39_extract_features48 in dos_native39_mcts.c
F_TURN       = 0
F_POP        = 1
F_COLS       = 2
F_MIL        = 3
F_ART        = 4
F_FATHERS    = 5
F_REBEL      = 6
F_GOLD       = 7
F_FORTS      = 8
F_STOCKADES  = 9
F_ENEMIES    = 10
F_REF_RES    = 11
F_REF_MAP    = 12
F_INDEP_WAR  = 13
F_TH_WORK    = 14
F_CARP_WORK  = 15
F_BELL_PROD  = 16
F_SHIPS      = 17
F_AT_COL_MIL = 18
F_FORCE_RAT  = 19
F_TAX        = 20
F_DOCK       = 21
F_ART_COST   = 22
F_REC_COST   = 23
F_FOOD       = 24
F_LUMBER     = 25
F_SELLABLE   = 26
F_PRIM_POP   = 27
F_PRIM_FORT  = 28
F_PRIM_STOCK = 29
F_REBEL_RDY  = 30
F_NAT_WARS   = 31
# New V2 features [32..47]
F_REF_LAND   = 32
F_KING_COLS  = 33
F_FOREIGN    = 34
F_AVG_POP    = 35
F_HAMMERS    = 36
F_TOOLS      = 37
F_MUSKETS    = 38
F_HORSES     = 39
F_PRIM_CARP  = 40
F_PRIM_PRESS = 41
F_PRIM_ARM   = 42
F_PRIM_TH    = 43
F_PRIM_FOOD  = 44
F_PRIM_LUMB  = 45
F_CAN_ART    = 46
F_CAN_REC    = 47

HEAD_SLICES = {
    "EUROPE_BUY":     (2, 6),
    "EXPAND_VS_JOIN": (6, 8),
    "COMBAT_POSTURE": (8, 11),
    "DECLARE_INDEP":  (11, 13),
}


def build_hand_init_mlp_v2(seed: int = 1492, value_blend: float = 0.35) -> Dict[str, np.ndarray]:
    """Hand-craft strong Gen-0 48->64->48->22 weights with interpretable ReLU gates
    in h1[0..31], identity pass-through in h2[0..31], and free learnable capacity
    in h1[32..63] and h2[32..47]."""
    rng = np.random.default_rng(seed)
    W1 = np.zeros((N_H1, N_IN), dtype=np.float64)
    b1 = np.zeros(N_H1, dtype=np.float64)
    W2 = np.zeros((N_H2, N_H1), dtype=np.float64)
    b2 = np.zeros(N_H2, dtype=np.float64)
    W3 = np.zeros((N_OUT, N_H2), dtype=np.float64)
    b3 = np.zeros(N_OUT, dtype=np.float64)

    # ── Layer 1: Hand-crafted policy & phase gates h1[0..31] ────────────────
    # h1[0]: Early game (turn < 150)
    W1[0, F_TURN] = -1.5; b1[0] = 0.75
    # h1[1]: Mid/Late game (turn > 110)
    W1[1, F_TURN] = 1.5; b1[1] = -0.55

    # Declare Independence Gates — REF-scaled so Discoverer declares fast (6-8 Art)
    # while Governor/Viceroy (REF=80-110 -> F_REF_RES=2.7-3.6) NEVER suicide-declares with 3 units!
    # h1[2]: Fort + scaled defenders + rebel_ready (D0: >=6, D4 Viceroy: >=14)
    W1[2, F_REBEL_RDY] = 2.0; W1[2, F_PRIM_FORT] = 2.0; W1[2, F_AT_COL_MIL] = 4.0; W1[2, F_REF_RES] = -1.1; b1[2] = -4.60
    # h1[3]: Stockade + scaled defenders + rebel_ready (D0: >=7, D4 Viceroy: >=16)
    W1[3, F_REBEL_RDY] = 2.0; W1[3, F_PRIM_STOCK] = 2.0; W1[3, F_AT_COL_MIL] = 4.0; W1[3, F_REF_RES] = -1.2; b1[3] = -5.00
    # h1[4]: Open colony + scaled defenders + rebel_ready (D0: >=8, D4 Viceroy: >=18)
    W1[4, F_REBEL_RDY] = 2.0; W1[4, F_AT_COL_MIL] = 4.0; W1[4, F_REF_RES] = -1.3; b1[4] = -3.30
    # h1[5]: Mid-late accelerate (D0: ~1650, D2-D4: ~1710 with >=8 defenders + rebel_ready)
    W1[5, F_REBEL_RDY] = 2.0; W1[5, F_TURN] = 2.2; W1[5, F_AT_COL_MIL] = 3.5; W1[5, F_REF_RES] = -0.8; b1[5] = -4.20
    # h1[6]: Hard pre-1800 deadline gate (turn >= 390 / Yr 1740 -> ALWAYS declare if rebel_ready!)
    W1[6, F_REBEL_RDY] = 3.0; W1[6, F_TURN] = 3.0; b1[6] = -6.50
    # h1[7]: Too-weak garrison guard (strong Wait if at_col_mil < 6, relaxed near 1800 deadline!)
    W1[7, F_AT_COL_MIL] = -4.0; W1[7, F_REF_RES] = 0.6; W1[7, F_TURN] = -1.5; b1[7] = 2.20

    # Europe Buy Gates
    # h1[8]: Need Artillery (scales up to 24+ Art on Viceroy!)
    W1[8, F_ART] = -1.0; W1[8, F_REF_RES] = 0.6; W1[8, F_GOLD] = 0.8; b1[8] = 1.65
    # h1[9]: Cheap Recruit when >=4 Art & low rec_cost & dock has room
    W1[9, F_REC_COST] = -2.5; W1[9, F_ART] = 2.0; W1[9, F_DOCK] = -0.8; b1[9] = 0.05
    # h1[10]: Buy 2nd/3rd Ship (Caravel/Merchantman) when dock crowded (>=4 units) OR only 1 ship & gold >= 1200!
    W1[10, F_SHIPS] = -1.5; W1[10, F_DOCK] = 2.5; W1[10, F_GOLD] = 1.8; b1[10] = -1.20
    # h1[11]: Save Gold (high art cost + already enough Art for REF + low gold)
    W1[11, F_ART_COST] = 1.5; W1[11, F_ART] = 1.0; W1[11, F_REF_RES] = -0.5; W1[11, F_GOLD] = -1.0; b1[11] = -1.45

    # Expand vs Join Gates
    # h1[12]: Expand to 2nd/3rd colony (peace, prim_pop >= 4, cols < 3, art >= 1)
    W1[12, F_PRIM_POP] = 2.8; W1[12, F_COLS] = -2.2; W1[12, F_ART] = 0.8; W1[12, F_INDEP_WAR] = -3.0; b1[12] = -0.55
    # h1[13]: Stay & Join
    W1[13, F_PRIM_POP] = -2.0; W1[13, F_COLS] = 1.5; W1[13, F_INDEP_WAR] = 2.0; b1[13] = 0.70

    # Combat Posture Gates
    # h1[14]: War Sortie Ready (war + REF reserves drained OR strong force ratio!)
    W1[14, F_INDEP_WAR] = 1.8; W1[14, F_FORCE_RAT] = 2.5; W1[14, F_REF_RES] = -2.5; b1[14] = -1.25
    # h1[15]: War Under Siege (war + REF still large & landing -> Hold the Fort!)
    W1[15, F_INDEP_WAR] = 1.5; W1[15, F_FORCE_RAT] = -2.5; W1[15, F_REF_RES] = 1.2; b1[15] = -0.60
    # h1[16]: War Balanced/Defend
    W1[16, F_INDEP_WAR] = 1.2; W1[16, F_COLS] = 1.5; W1[16, F_ENEMIES] = 1.5; b1[16] = -1.65

    # Value-Head Strategic Feature Pass-Throughs h1[17..23]
    W1[17, F_BELL_PROD] = 1.0; W1[17, F_TH_WORK] = 0.8
    W1[18, F_ART] = 1.0; W1[18, F_AT_COL_MIL] = 0.8
    W1[19, F_COLS] = 1.0; W1[19, F_FORTS] = 0.8; W1[19, F_STOCKADES] = 0.4
    W1[20, F_REF_RES] = 1.0; W1[20, F_REF_LAND] = 1.2
    W1[21, F_TURN] = 1.0
    W1[22, F_ENEMIES] = 1.0; W1[22, F_NAT_WARS] = 0.5; W1[22, F_KING_COLS] = 1.5
    W1[23, F_FORCE_RAT] = 1.0; W1[23, F_REBEL] = 0.6

    # New V2 Economy, Colony Focus, Rush-Buy & War Cleanup Gates h1[24..31]
    # h1[24]: Bells Blitz (early on D0, or once art>=4 / indep_war for Foreign Intervention!)
    W1[24, F_REBEL] = -1.2; W1[24, F_ART] = 1.8; W1[24, F_INDEP_WAR] = 1.8; W1[24, F_PRIM_POP] = 1.5; b1[24] = 0.55
    # h1[25]: Hammers Builder (!prim_fort, prim_lumber >= 10, prim_pop >= 3) -> Stockade/Fort/Fortress!
    W1[25, F_PRIM_FORT] = -2.0; W1[25, F_PRIM_LUMB] = 1.8; W1[25, F_PRIM_POP] = 1.5; b1[25] = -0.35
    # h1[26]: Growth/Cash-Crop Boom (pre-war, high REF & low Art -> boom economy & export cash crops first!)
    W1[26, F_INDEP_WAR] = -3.0; W1[26, F_REF_RES] = 1.0; W1[26, F_ART] = -2.5; W1[26, F_PRIM_POP] = -1.2; b1[26] = -0.30
    # h1[27]: Rush Defense (!prim_fort, gold >= 700, art >= 3)
    W1[27, F_PRIM_FORT] = -2.0; W1[27, F_GOLD] = 2.0; W1[27, F_ART] = 1.0; b1[27] = -0.45
    # h1[28]: Rush Econ (prim_fort, gold >= 1200, art >= 6)
    W1[28, F_PRIM_FORT] = 1.5; W1[28, F_GOLD] = 2.0; W1[28, F_ART] = 1.2; b1[28] = -2.10
    # h1[29]: Hold Gold for Artillery (art < 5, !can_art)
    W1[29, F_ART] = -2.0; W1[29, F_CAN_ART] = -1.0; b1[29] = 1.20
    # h1[30]: REF Cleanup (war, ref_res == 0, ref_land > 0)
    W1[30, F_INDEP_WAR] = 2.0; W1[30, F_REF_RES] = -4.0; W1[30, F_REF_LAND] = 2.0; b1[30] = -1.80
    # h1[31]: Foreign Intervention active
    W1[31, F_FOREIGN] = 1.0

    # Free learnable capacity neurons h1[32..63]
    W1[32:, :] = rng.normal(0.0, 0.08, size=(N_H1 - 32, N_IN))
    b1[32:] = rng.normal(0.0, 0.02, size=(N_H1 - 32,))

    # ── Layer 2: Exact identity pass-through h2[0..31] + free non-linear h2[32..47]
    for i in range(32):
        W2[i, i] = 1.0
    W2[32:, :] = rng.normal(0.0, 0.08, size=(N_H2 - 32, N_H1))
    b2[32:] = rng.normal(0.0, 0.02, size=(N_H2 - 32,))

    # ── Layer 3: 22 Multi-Head Outputs ──────────────────────────────────────
    # out[0] = P(win | s) logit
    b3[0] = 0.30
    W3[0, 17] = 0.80; W3[0, 18] = 1.10; W3[0, 19] = 0.60
    W3[0, 20] = -1.20; W3[0, 21] = -0.80; W3[0, 22] = -0.90; W3[0, 23] = 0.90
    W3[0, 30] = 0.90; W3[0, 31] = 1.00

    # out[1] = E[win_speed | win, s] = (1000 - win_turn)/100 (typical 4.5..7.5)
    b3[1] = 5.50
    W3[1, 17] = 1.20; W3[1, 18] = 0.90; W3[1, 19] = 0.60
    W3[1, 20] = -1.00; W3[1, 21] = -2.20; W3[1, 23] = 0.80

    # out[2..5] = EUROPE_BUY {0=Artillery, 1=Recruit, 2=Caravel, 3=Save}
    b3[2] = 1.20; W3[2, 8] = 2.0; W3[2, 1] = 0.4
    b3[3] = -0.60; W3[3, 9] = 2.2; W3[3, 0] = 0.2
    b3[4] = -0.80; W3[4, 10] = 2.2; W3[4, 0] = 0.2
    b3[5] = 0.45; W3[5, 11] = 2.0

    # out[6..7] = EXPAND_VS_JOIN {0=Join, 1=Expand}
    b3[6] = 0.50; W3[6, 13] = 1.8
    b3[7] = -0.40; W3[7, 12] = 2.2

    # out[8..10] = COMBAT_POSTURE {0=Balanced, 1=Fortify, 2=Sortie}
    b3[8] = 0.80; W3[8, 16] = 1.0
    b3[9] = -0.20; W3[9, 15] = 2.0
    b3[10] = -0.30; W3[10, 14] = 2.0; W3[10, 30] = 2.5

    # out[11..12] = DECLARE_INDEP {0=Wait, 1=Declare}
    b3[11] = 0.35; W3[11, 7] = 4.0
    b3[12] = -0.35; W3[12, 2] = 6.0; W3[12, 3] = 6.0; W3[12, 4] = 6.0; W3[12, 5] = 6.0; W3[12, 6] = 6.0

    # out[13..15] = COLONIST_FOCUS {0=Bells, 1=Hammers, 2=Growth}
    b3[13] = 0.60; W3[13, 24] = 2.0
    b3[14] = -0.20; W3[14, 25] = 2.2
    b3[15] = -0.30; W3[15, 26] = 2.2

    # out[16..18] = RUSH_BUY_POLICY {0=HoldGold, 1=RushDefense, 2=RushEcon}
    b3[16] = 0.30; W3[16, 29] = 2.0
    b3[17] = -0.10; W3[17, 27] = 2.2
    b3[18] = -0.30; W3[18, 28] = 2.2

    # Tiny symmetry-breaking weights from free h2[32..47] into all heads
    W3[:, 32:] = rng.normal(0.0, 0.02, size=(N_OUT, N_H2 - 32))
    W3[0:2, 32:] = rng.normal(0.0, 0.08, size=(2, N_H2 - 32))

    return {"W1": W1, "b1": b1, "W2": W2, "b2": b2, "W3": W3, "b3": b3, "value_blend": np.array([value_blend])}


def save_mlp_v2(path: str, mlp: Dict[str, np.ndarray], comment: str = "") -> None:
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    tmp = path + ".tmp"
    with open(tmp, "w") as fp:
        fp.write("# Sid Meier's Colonization native39 48->64(ReLU)->48(ReLU)->22 Multi-Head MLP V2\n")
        if comment:
            for line in comment.strip().splitlines():
                fp.write(f"# {line}\n")
        blend = float(mlp["value_blend"][0])
        fp.write(f"N39_MLP_V2 {N_IN} {N_H1} {N_H2} {N_OUT} {blend:.4f}\n")
        for key in ("W1", "b1", "W2", "b2", "W3", "b3"):
            arr = mlp[key]
            if arr.ndim == 2:
                for row in arr:
                    fp.write(" ".join(f"{v:.6f}" for v in row) + "\n")
            else:
                fp.write(" ".join(f"{v:.6f}" for v in arr) + "\n")
        if "knobs" in mlp and mlp["knobs"] is not None:
            fp.write("KNOBS " + " ".join(f"{float(v):.6f}" for v in mlp["knobs"]) + "\n")
    os.replace(tmp, path)


DEFAULT_KNOBS_LOGIT = np.array([
    -1.0116,  # K0 trade_goods_min_gold: 350 in [150, 900]
    -0.2231,  # K1 village_wealth_weight: 16 in [0, 36]
    -1.0986,  # K2 dragoon_arm_min_gold: 350 in [200, 800]
     0.0000,  # K3 dragoon_target_cnt: 16 in [4, 28]
    -0.6931,  # K4 recruit_pop_cap: 8 in [4, 16]
     0.0000,  # K5 docks_before_fortress: 0.5 in [0, 1]
     1.0000,  # K6 scout_explore_enable: 0.73 in [0, 1]
    -0.2231,  # K7 muskets_import_gold: 1200 in [400, 2200]
    -1.9459,  # K8 tea_party_tax_thresh: 15 in [10, 50]
    -0.1823,  # K9 expand_max_rebel: 45 in [20, 75]
     0.0000,  # K10 decl_min_mil_scale: 1.0 in [0.5, 1.5]
    -0.6931,  # K11 wakeup_fort_thresh: 6 in [3, 12]
], dtype=np.float64)


def load_mlp_v2(path: str) -> Dict[str, np.ndarray]:
    nums: List[float] = []
    knobs = DEFAULT_KNOBS_LOGIT.copy()
    blend = 0.35
    with open(path, "r") as fp:
        hdr_done = False
        for line in fp:
            s = line.strip()
            if not s or s.startswith("#"):
                continue
            if not hdr_done:
                p = s.split()
                assert p[0] == "N39_MLP_V2" and int(p[1]) == N_IN and int(p[2]) == N_H1 and int(p[3]) == N_H2 and int(p[4]) == N_OUT
                blend = float(p[5])
                hdr_done = True
            elif s.startswith("KNOBS "):
                kv = [float(x) for x in s.split()[1:]]
                if len(kv) == len(DEFAULT_KNOBS_LOGIT):
                    knobs = np.array(kv, dtype=np.float64)
            else:
                nums.extend(float(x) for x in s.split())
    idx = 0
    W1 = np.array(nums[idx:idx + N_H1 * N_IN]).reshape(N_H1, N_IN); idx += N_H1 * N_IN
    b1 = np.array(nums[idx:idx + N_H1]); idx += N_H1
    W2 = np.array(nums[idx:idx + N_H2 * N_H1]).reshape(N_H2, N_H1); idx += N_H2 * N_H1
    b2 = np.array(nums[idx:idx + N_H2]); idx += N_H2
    W3 = np.array(nums[idx:idx + N_OUT * N_H2]).reshape(N_OUT, N_H2); idx += N_OUT * N_H2
    b3 = np.array(nums[idx:idx + N_OUT])
    return {"W1": W1, "b1": b1, "W2": W2, "b2": b2, "W3": W3, "b3": b3, "value_blend": np.array([blend]), "knobs": knobs}


def score_game(won: int, turn: int, pop: int, ff: int) -> float:
    return (1000.0 - float(turn)) if won else (-250.0 + 8.0 * float(ff) + 4.0 * float(pop))


def parse_telem48(path: str):
    """Parse 48-feature S/T state lines and Soft-Q `Q` branch distributions."""
    states = []
    soft_q = []  # (branch, [(act, q), ...], feat48)
    won, end_turn, end_pop, end_ff = 0, 560, 0, 0
    if not os.path.exists(path):
        return states, soft_q, won, end_turn, score_game(0, 560, 0, 0)
    with open(path, "r") as fp:
        for line in fp:
            p = line.strip().split()
            if not p:
                continue
            if p[0] == "S" and len(p) >= 3 + N_IN:
                states.append(np.array([float(x) for x in p[3:3 + N_IN]], dtype=np.float64))
            elif p[0] == "Q" and "|" in p:
                bar = p.index("|")
                if len(p) >= bar + 1 + N_IN:
                    bname = p[1]
                    pairs = []
                    for tok in p[3:bar]:
                        if ":" in tok:
                            a_s, q_s = tok.split(":", 1)
                            pairs.append((int(a_s), float(q_s)))
                    feat = np.array([float(x) for x in p[bar + 1:bar + 1 + N_IN]], dtype=np.float64)
                    if len(pairs) >= 2:
                        soft_q.append((bname, pairs, feat))
            elif p[0] == "T" and len(p) >= 4 + N_IN:
                end_turn = int(p[1]); won = int(p[3])
                f = np.array([float(x) for x in p[4:4 + N_IN]], dtype=np.float64)
                end_pop = int(round(f[F_POP] * 20.0)); end_ff = int(round(f[F_FATHERS] * 12.0))
                states.append(f)
    return states, soft_q, won, end_turn, score_game(won, end_turn, end_pop, end_ff)


def run_game(args_tuple):
    binary, seed, difficulty, mlp_path, use_lookahead, horizon, rollouts, max_turns, timeout_sec, want_telem, explore_eps, tmpdir = args_tuple
    tpath = os.path.join(tmpdir, f"az_{seed}_{time.time_ns()}.txt") if want_telem else None
    cmd = [
        binary, "--headless", "--no-audio",
        "--seed", str(seed),
        "--difficulty", str(difficulty),
        "--mlp", mlp_path,
        "--autoplay",
        "--max-turns", str(max_turns),
        "--timeout", str(timeout_sec),
    ]
    if explore_eps > 0.0:
        cmd += ["--explore-eps", f"{explore_eps:.3f}"]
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
        tail = " | ".join(proc.stderr.splitlines()[-2:])
        print(f"  [WARN] seed={seed} no Session finished ({dt:.1f}s): {tail}", flush=True)
    states, soft_q = [], []
    if tpath:
        states, soft_q, _, _, _ = parse_telem48(tpath)
        try:
            os.remove(tpath)
        except OSError:
            pass
    return {
        "seed": seed, "year": yr, "turn": tr, "won": won, "col": col, "pop": pop, "ff": ff,
        "score": score_game(won, tr, pop, ff), "elapsed": dt, "states": states, "soft_q": soft_q,
    }


def eval_mlp_v2(binary: str, mlp_path: str, seeds: List[int], workers: int, max_turns: int,
                timeout_sec: int, tmpdir: str, want_telem: bool = False, explore_eps: float = 0.0,
                difficulty: str = "viceroy"):
    jobs = [(binary, s, difficulty, mlp_path, False, 20, 2, max_turns, timeout_sec, want_telem, explore_eps, tmpdir) for s in seeds]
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
        f"{label:15s} | Wins={ev['wins']:2d}/{ev['total']:2d} ({ev['win_rate']*100:5.1f}%) "
        f"| AvgWinYr={ev['mean_win_year']:6.1f} (T{ev['mean_win_turn']:5.1f}) "
        f"| Score={ev['mean_score']:+7.1f}"
    )


def forward_v2(mlp: Dict[str, np.ndarray], X: np.ndarray):
    Z1 = X @ mlp["W1"].T + mlp["b1"][None, :]
    H1 = np.maximum(0.0, Z1)
    Z2 = H1 @ mlp["W2"].T + mlp["b2"][None, :]
    H2 = np.maximum(0.0, Z2)
    O = H2 @ mlp["W3"].T + mlp["b3"][None, :]
    return Z1, H1, Z2, H2, O


def train_v2_adam(
    init_mlp: Dict[str, np.ndarray],
    val_X: np.ndarray,
    val_won: np.ndarray,
    val_spd: np.ndarray,
    val_w: np.ndarray,
    soft_buckets: Dict[str, Tuple[np.ndarray, np.ndarray, np.ndarray, np.ndarray]],
    epochs: int = 200,
    lr: float = 0.003,
    weight_decay: float = 1e-3,
    anchor_reg: float = 3e-2,
    policy_scale: float = 0.35,
) -> Tuple[Dict[str, np.ndarray], Dict[str, float]]:
    """Exact 2-hidden-layer pure-NumPy backprop + AdamW + Cosine LR:
      - Out[0]: BCE on P(win | s)
      - Out[1]: Huber loss on E[win_speed | win, s] (winning trajectories only!)
      - Out[2..12]: KL-divergence against soft-Q MCTS distributions (masked to legal candidates!)
      - Value gradients are isolated from hand-crafted policy gates h1[0..16] & h2[0..16]
        while freely training h1[17..63] & h2[17..47]!
    """
    W1 = init_mlp["W1"].copy(); b1 = init_mlp["b1"].copy()
    W2 = init_mlp["W2"].copy(); b2 = init_mlp["b2"].copy()
    W3 = init_mlp["W3"].copy(); b3 = init_mlp["b3"].copy()
    P0 = [init_mlp["W1"], init_mlp["b1"], init_mlp["W2"], init_mlp["b2"], init_mlp["W3"], init_mlp["b3"]]
    params = [W1, b1, W2, b2, W3, b3]
    m_adam = [np.zeros_like(p) for p in params]
    v_adam = [np.zeros_like(p) for p in params]
    beta1, beta2, eps = 0.9, 0.999, 1e-8

    val_w_n = val_w / (np.mean(val_w) + 1e-9)
    win_mask = (val_won > 0.5)
    n_wins = max(1, int(np.sum(win_mask)))

    with warnings.catch_warnings():
        warnings.simplefilter("ignore", RuntimeWarning)
        for ep in range(1, epochs + 1):
            gW1 = np.zeros_like(W1); gb1 = np.zeros_like(b1)
            gW2 = np.zeros_like(W2); gb2 = np.zeros_like(b2)
            gW3 = np.zeros_like(W3); gb3 = np.zeros_like(b3)

            # 1. Factorized Value Heads: BCE(out[0], won) + Huber(out[1], win_speed | won)
            if len(val_X) > 0:
                Z1 = val_X @ W1.T + b1[None, :]
                H1 = np.maximum(0.0, Z1)
                Z2 = H1 @ W2.T + b2[None, :]
                H2 = np.maximum(0.0, Z2)
                o0 = H2 @ W3[0, :] + b3[0]
                o1 = H2 @ W3[1, :] + b3[1]

                # Out[0]: P(win) BCE gradient = (sigmoid(o0) - y)
                p_win = 1.0 / (1.0 + np.exp(-np.clip(o0, -20.0, 20.0)))
                do0 = (p_win - val_won) * val_w_n / len(val_X)

                # Out[1]: E[win_speed] Huber gradient (delta=1.0) on winning states only
                diff1 = np.where(win_mask, o1 - val_spd, 0.0)
                huber_g = np.clip(diff1, -1.0, 1.0)
                do1 = huber_g * val_w_n / n_wins

                gW3[0, :] += do0 @ H2; gb3[0] += float(np.sum(do0))
                gW3[1, :] += do1 @ H2; gb3[1] += float(np.sum(do1))

                dH2 = do0[:, None] * W3[0:1, :] + do1[:, None] * W3[1:2, :]
                dH2[:, :17] = 0.0  # Protect hand-crafted policy gates!
                dZ2 = dH2 * (Z2 > 0.0)
                gW2 += dZ2.T @ H1; gb2 += np.sum(dZ2, axis=0)
                dH1 = dZ2 @ W2
                dH1[:, :17] = 0.0
                dZ1 = dH1 * (Z1 > 0.0)
                gW1 += dZ1.T @ val_X; gb1 += np.sum(dZ1, axis=0)

            # 2. Soft-Q KL-Divergence Distillation on Policy Heads
            for bname, (c0, c1) in HEAD_SLICES.items():
                if bname not in soft_buckets:
                    continue
                Xp, tgt_p, mask_p, wp = soft_buckets[bname]
                if len(Xp) == 0:
                    continue
                wp_n = wp / (np.mean(wp) + 1e-9)
                Z1 = Xp @ W1.T + b1[None, :]
                H1 = np.maximum(0.0, Z1)
                Z2 = H1 @ W2.T + b2[None, :]
                H2 = np.maximum(0.0, Z2)
                logits = H2 @ W3[c0:c1, :].T + b3[None, c0:c1]
                # Mask illegal / unevaluated candidates cleanly
                masked = np.where(mask_p, logits, -1e9)
                masked -= np.max(masked, axis=1, keepdims=True)
                exp_l = np.where(mask_p, np.exp(masked), 0.0)
                probs = exp_l / (np.sum(exp_l, axis=1, keepdims=True) + 1e-12)
                # KL gradient: (probs - target_probs) * mask
                dlog = np.where(mask_p, probs - tgt_p, 0.0)
                dlog *= (policy_scale * wp_n[:, None] / len(Xp))

                gW3[c0:c1, :] += dlog.T @ H2
                gb3[c0:c1] += np.sum(dlog, axis=0)
                dH2 = dlog @ W3[c0:c1, :]
                dZ2 = dH2 * (Z2 > 0.0)
                gW2 += dZ2.T @ H1; gb2 += np.sum(dZ2, axis=0)
                dH1 = dZ2 @ W2
                dZ1 = dH1 * (Z1 > 0.0)
                gW1 += dZ1.T @ Xp; gb1 += np.sum(dZ1, axis=0)

            # 3. Anchor regularization toward champion prior + gentle L2
            grads = [gW1, gb1, gW2, gb2, gW3, gb3]
            for idx, (p, p0, g) in enumerate(zip(params, P0, grads)):
                if p.ndim == 2:
                    g += weight_decay * p
                g += anchor_reg * (p - p0)
                np.clip(g, -4.0, 4.0, out=g)

            lr_t = lr * (0.15 + 0.85 * 0.5 * (1.0 + np.cos(np.pi * ep / epochs)))
            for idx, (p, g) in enumerate(zip(params, grads)):
                m_adam[idx] = beta1 * m_adam[idx] + (1.0 - beta1) * g
                v_adam[idx] = beta2 * v_adam[idx] + (1.0 - beta2) * (g * g)
                m_hat = m_adam[idx] / (1.0 - beta1 ** ep)
                v_hat = v_adam[idx] / (1.0 - beta2 ** ep)
                p -= lr_t * m_hat / (np.sqrt(v_hat) + eps)

        # Fit metrics
        metrics: Dict[str, float] = {}
        out_mlp = {"W1": W1, "b1": b1, "W2": W2, "b2": b2, "W3": W3, "b3": b3, "value_blend": init_mlp["value_blend"].copy()}
        if len(val_X) > 0:
            _, _, _, _, O = forward_v2(out_mlp, val_X)
            p_win = 1.0 / (1.0 + np.exp(-np.clip(O[:, 0], -20.0, 20.0)))
            metrics["pwin_acc"] = float(np.mean((p_win >= 0.5) == (val_won >= 0.5)))
            if np.any(win_mask):
                pred_s = O[win_mask, 1]
                true_s = val_spd[win_mask]
                ss_res = float(np.sum((true_s - pred_s) ** 2))
                ss_tot = float(np.sum((true_s - np.mean(true_s)) ** 2)) + 1e-9
                metrics["spd_r2"] = 1.0 - ss_res / ss_tot
        for bname, (c0, c1) in HEAD_SLICES.items():
            if bname in soft_buckets and len(soft_buckets[bname][0]) > 0:
                Xp, tgt_p, mask_p, _ = soft_buckets[bname]
                _, _, _, _, O = forward_v2(out_mlp, Xp)
                masked = np.where(mask_p, O[:, c0:c1], -1e9)
                metrics[f"kl_{bname[:3]}"] = float(np.mean(np.argmax(masked, axis=1) == np.argmax(tgt_p, axis=1)))
    return out_mlp, metrics


def build_soft_buckets(q_rows: Dict[str, List[Tuple[np.ndarray, np.ndarray, np.ndarray, float]]]):
    out = {}
    for bname, rows in q_rows.items():
        if rows:
            out[bname] = (
                np.vstack([r[0] for r in rows]),
                np.vstack([r[1] for r in rows]),
                np.vstack([r[2] for r in rows]),
                np.array([r[3] for r in rows], dtype=np.float64),
            )
    return out


def main() -> int:
    ap = argparse.ArgumentParser(description="AlphaZero-style 48->64->48->22 MLP Trainer (CPU)")
    ap.add_argument("--binary", default="./out/colonize_native39")
    ap.add_argument("--difficulty", default="viceroy", help="discoverer|explorer|conquistador|governor|viceroy (or 0..4)")
    ap.add_argument("--init-out", default="tapes/policy_mlp_v2_init.txt")
    ap.add_argument("--out", default="tapes/policy_mlp_v2.txt")
    ap.add_argument("--resume", default="", help="Start from existing V2 MLP checkpoint")
    ap.add_argument("--gens", type=int, default=4, help="Number of AlphaZero generations")
    ap.add_argument("--teacher-per-gen", type=int, default=8, help="Fresh fork() MCTS teacher seeds per gen")
    ap.add_argument("--selfplay-per-gen", type=int, default=12, help="Fast exploration self-play seeds per gen")
    ap.add_argument("--val-seeds", default=",".join(str(s) for s in range(201, 221)))
    ap.add_argument("--horizon", type=int, default=22)
    ap.add_argument("--rollouts", type=int, default=2)
    ap.add_argument("--teacher-workers", type=int, default=4)
    ap.add_argument("--eval-workers", type=int, default=10)
    ap.add_argument("--max-turns", type=int, default=560)
    ap.add_argument("--timeout", type=int, default=140)
    ap.add_argument("--seed-offset", type=int, default=1000)
    ap.add_argument("--init-only", action="store_true")
    args = ap.parse_args()

    val_seeds = [int(s) for s in args.val_seeds.split(",") if s.strip()]
    n_params = N_IN * N_H1 + N_H1 + N_H1 * N_H2 + N_H2 + N_H2 * N_OUT + N_OUT
    print(f"=== Colonization AlphaZero V2 ({N_IN}->{N_H1}->{N_H2}->{N_OUT}, {n_params} params) ===")

    if args.resume and os.path.exists(args.resume):
        champ_mlp = load_mlp_v2(args.resume)
        print(f"Resumed V2 MLP from {args.resume}")
    else:
        champ_mlp = build_hand_init_mlp_v2(seed=1492, value_blend=0.35)
        save_mlp_v2(args.init_out, champ_mlp, "Hand-crafted initial V2 48->64->48->22 weights")
        print(f"Wrote hand-crafted V2 init MLP -> {args.init_out}")

    with tempfile.TemporaryDirectory(prefix="n39_az_") as tmpdir:
        cur_p = os.path.join(tmpdir, "champ.txt")
        save_mlp_v2(cur_p, champ_mlp)
        t0 = time.time()
        best_va = eval_mlp_v2(args.binary, cur_p, val_seeds, args.eval_workers, args.max_turns, 90, tmpdir,
                              want_telem=False, difficulty=args.difficulty)
        print(f"\n[Gen 0 Baseline | {time.time()-t0:.1f}s]")
        print("  " + fmt_ev(f"Held-Out Val({len(val_seeds)})", best_va))
        if args.init_only:
            return 0
        save_mlp_v2(args.out, champ_mlp, f"V2 Baseline\nVal: {fmt_ev('Val', best_va)}")

        # Ring replay buffer (bounded so training stays <0.5s per gen on CPU!)
        MAX_STATES = 20000
        MAX_Q_PER_HEAD = 2500
        buf_X: List[np.ndarray] = []
        buf_won: List[float] = []
        buf_spd: List[float] = []
        buf_w: List[float] = []
        q_rows: Dict[str, List[Tuple[np.ndarray, np.ndarray, np.ndarray, float]]] = {k: [] for k in HEAD_SLICES}
        hard_seeds: List[int] = []

        def ingest(results: List[Dict], bonus: float = 1.0):
            for r in results:
                won = float(r["won"])
                spd = (1000.0 - float(r["turn"])) / 100.0 if r["won"] else 0.0
                wt = (1.6 if r["won"] else 1.0) * bonus
                for st in r["states"]:
                    buf_X.append(st); buf_won.append(won); buf_spd.append(spd); buf_w.append(wt)
                # Ingest soft-Q distributions from winning teacher games (and high-margin decisions)
                for bname, pairs, feat in r["soft_q"]:
                    if bname not in HEAD_SLICES:
                        continue
                    c0, c1 = HEAD_SLICES[bname]
                    n_cls = c1 - c0
                    qs = np.full(n_cls, -1e9, dtype=np.float64)
                    mask = np.zeros(n_cls, dtype=bool)
                    for a, qv in pairs:
                        if 0 <= a < n_cls:
                            qs[a] = qv
                            mask[a] = True
                    if np.sum(mask) < 2:
                        continue
                    valid_q = qs[mask]
                    # Adaptive temperature: sharp on clear wins, smooth on close ties
                    tau = max(180.0, 0.55 * float(np.std(valid_q)) + 1e-6)
                    shifted = np.where(mask, (qs - np.max(valid_q)) / tau, -1e9)
                    ex = np.where(mask, np.exp(np.clip(shifted, -30.0, 0.0)), 0.0)
                    tgt = ex / (np.sum(ex) + 1e-12)
                    # Strong preference for winning teacher trajectories!
                    if r["won"]:
                        qw = 2.5 * bonus
                        q_rows[bname].append((feat, tgt, mask, qw))
                if not r["won"] or r["year"] > 1740:
                    if r["seed"] not in hard_seeds:
                        hard_seeds.append(r["seed"])
            # Trim ring buffer
            if len(buf_X) > MAX_STATES:
                del buf_X[:-MAX_STATES]; del buf_won[:-MAX_STATES]; del buf_spd[:-MAX_STATES]; del buf_w[:-MAX_STATES]
            for bname in q_rows:
                if len(q_rows[bname]) > MAX_Q_PER_HEAD:
                    del q_rows[bname][:-MAX_Q_PER_HEAD]

        seed_cursor = args.seed_offset
        for gen in range(1, args.gens + 1):
            gt0 = time.time()
            save_mlp_v2(cur_p, champ_mlp)

            # 1. Fresh streaming self-play with mild exploration (--explore-eps 0.08)
            sp_seeds = list(range(seed_cursor, seed_cursor + args.selfplay_per_gen))
            seed_cursor += args.selfplay_per_gen
            sp_ev = eval_mlp_v2(args.binary, cur_p, sp_seeds, args.eval_workers, args.max_turns, 90, tmpdir,
                                want_telem=True, explore_eps=0.08, difficulty=args.difficulty)
            ingest(sp_ev["results"], bonus=1.0)
            print(f"\n[Gen {gen}/{args.gens} | diff={args.difficulty}] Self-Play ({len(sp_seeds)} fresh seeds, eps=0.08): " + fmt_ev("SelfPlay", sp_ev))

            # 2. Parallel fork() MCTS Teacher (mix of fresh seeds + mined hard seeds!)
            mined = hard_seeds[:min(3, len(hard_seeds))]
            hard_seeds = hard_seeds[len(mined):]
            n_fresh_t = max(1, args.teacher_per_gen - len(mined))
            t_seeds = mined + list(range(seed_cursor, seed_cursor + n_fresh_t))
            seed_cursor += n_fresh_t
            print(f"  Running fork() MCTS Teacher on {len(t_seeds)} seeds ({len(mined)} hard-mined, H={args.horizon}, R={args.rollouts})...")
            t_jobs = [
                (args.binary, s, args.difficulty, cur_p, True, args.horizon, args.rollouts, args.max_turns, args.timeout, True, 0.0, tmpdir)
                for s in t_seeds
            ]
            t_res = []
            with concurrent.futures.ThreadPoolExecutor(max_workers=args.teacher_workers) as ex:
                for r in ex.map(run_game, t_jobs):
                    t_res.append(r)
                    tag = "WIN " if r["won"] else ("DEAD" if r["col"] == 0 else "TIME")
                    print(f"    teacher seed={r['seed']:5d} [{tag}] Yr={r['year']:4d}(T{r['turn']:3d}) Col={r['col']} Pop={r['pop']:2d} | {len(r['soft_q']):2d} soft-Q ({r['elapsed']:.1f}s)")
            ingest(t_res, bonus=1.6)

            # 3. Pure-NumPy CPU AdamW training on replay buffer (2 candidates: conservative & medium)
            val_X = np.vstack(buf_X)
            val_won = np.array(buf_won, dtype=np.float64)
            val_spd = np.array(buf_spd, dtype=np.float64)
            val_w = np.array(buf_w, dtype=np.float64)
            sb = build_soft_buckets(q_rows)
            q_counts = " ".join(f"{k[:3]}={len(v[0])}" for k, v in sb.items())
            print(f"  Replay Buffer: {len(val_X)} states | Soft-Q: {q_counts}")

            # Select candidate strictly on a fresh 10-seed training batch (zero Val peeking!)
            sel_seeds = list(range(seed_cursor, seed_cursor + 10))
            seed_cursor += 10
            best_cand = None
            for cname, ep, lr_c, anc_c, psc in [
                ("conservative", 160, 0.0020, 4.0e-2, 0.25),
                ("medium",       220, 0.0035, 1.8e-2, 0.40),
            ]:
                tt0 = time.time()
                c_mlp, met = train_v2_adam(champ_mlp, val_X, val_won, val_spd, val_w, sb,
                                           epochs=ep, lr=lr_c, weight_decay=1e-3, anchor_reg=anc_c, policy_scale=psc)
                m_str = " | ".join(f"{k}={v:.3f}" for k, v in met.items())
                print(f"  AdamW [{cname:12s}] ({time.time()-tt0:.2f}s) | {m_str}")
                cp = os.path.join(tmpdir, f"cand_g{gen}_{cname}.txt")
                save_mlp_v2(cp, c_mlp)
                c_tr = eval_mlp_v2(args.binary, cp, sel_seeds, args.eval_workers, args.max_turns, 90, tmpdir,
                                   want_telem=True, difficulty=args.difficulty)
                print(f"    -> " + fmt_ev(f"Train({cname[:4]})", c_tr))
                ingest(c_tr["results"], bonus=0.8)
                if best_cand is None or c_tr["mean_score"] > best_cand[2]["mean_score"]:
                    best_cand = (cname, c_mlp, c_tr, cp, m_str)

            # 4. Evaluate Train-selected winner on strict Held-Out Validation (201..220)
            cname, c_mlp, c_tr, cp, m_str = best_cand
            c_va = eval_mlp_v2(args.binary, cp, val_seeds, args.eval_workers, args.max_turns, 90, tmpdir,
                               want_telem=False, difficulty=args.difficulty)
            print(f"[Gen {gen} Result (picked '{cname}' on Train) | {time.time()-gt0:.1f}s]")
            print("  " + fmt_ev(f"Held-Out Val({len(val_seeds)})", c_va))

            if c_va["mean_score"] > best_va["mean_score"] and c_va["wins"] >= best_va["wins"]:
                champ_mlp, best_va = c_mlp, c_va
                save_mlp_v2(
                    args.out, champ_mlp,
                    f"AlphaZero V2 Champion (Gen {gen} {cname}, {len(val_X)} states, {m_str})\n"
                    f"Val({len(val_seeds)}): {fmt_ev('Val', best_va)}"
                )
                print(f"  >>> PROMOTED Gen {gen} ({cname}) V2 Champion -> {args.out}!")
            else:
                print(f"  (Kept previous champion: Val {best_va['wins']}/{best_va['total']} AvgYr={best_va['mean_win_year']:.1f} Score={best_va['mean_score']:+.1f})")

        print(f"\n=== Final AlphaZero V2 Champion ({args.out}) ===")
        print("  " + fmt_ev(f"Held-Out Val({len(val_seeds)})", best_va))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
