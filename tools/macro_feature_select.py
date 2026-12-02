#!/usr/bin/env python3
"""
Macro-Strategy Feature Discovery & Selection (L1-Lasso + Ridge + Grouped 5-Fold CV + Permutation Importance).

Reads `M <turn> <year> <best_c> <q0> <q1> <q2> <q3> <q4> | <58 features>` telemetry lines
produced by `out/colonize_native39 --macro-lookahead --telemetry FILE` and discovers which
map/economic/military features best predict when each whole-strategy option beats `default`!

Usage:
    python3 tools/macro_feature_select.py /tmp/macro_1650_s*.tel
"""
import sys
import math
import glob
import os
import numpy as np

STRAT_NAMES = ["default", "aztec_native", "multi_expand", "bells_blitz", "mil_surge"]

FEAT_NAMES = [
    # 0..19: base features from n39_extract_features
    "turn_norm", "total_pop", "my_cols", "my_mil", "my_art",
    "my_ships", "rebel_pct", "fathers", "gold_norm", "fort_cnt",
    "stockade_cnt", "ref_reserves", "indep_war", "enemies_near_cols", "avg_col_x",
    "avg_col_y", "european_wars", "bells_rate", "cargo_stock", "mil_ratio",
    # 20..31: n39_extract_features32
    "tax_rate", "dock_cnt", "art_cost", "rec_cost", "total_food",
    "total_lumber", "total_sellable", "prim_pop", "prim_fort", "prim_stockade",
    "ready_50pct_rebel", "native_wars",
    # 32..47: n39_extract_features48
    "ref_map_land", "king_cols", "foreign_int", "avg_pop_per_col", "tot_hammers",
    "tot_tools", "tot_muskets", "tot_horses", "prim_carp", "prim_press",
    "prim_armory", "prim_th", "prim_food", "prim_lumber", "can_buy_art", "can_recruit",
    # 48..57: macro native/map context features
    "aztec_inca_villages", "coastal_villages", "nearest_rich_village_dist",
    "nearest_any_village_dist", "peaceful_tribes_ratio", "unexplored_nearby_ratio",
    "ships_in_new_world", "colony_pop_max", "fort_level", "difficulty",
]


def load_macro_data(paths):
    X, Q, groups = [], [], []
    for gi, path in enumerate(sorted(paths)):
        with open(path, "r") as f:
            for line in f:
                if not line.startswith("M "):
                    continue
                left, right = line.split("|", 1)
                lp = left.strip().split()
                rp = right.strip().split()
                if len(lp) < 9 or len(rp) < 58:
                    continue
                qs = [float(x) for x in lp[4:9]]
                feats = [float(x) for x in rp[:58]]
                X.append(feats)
                Q.append(qs)
                groups.append(gi)
    return np.array(X, dtype=np.float64), np.array(Q, dtype=np.float64), np.array(groups, dtype=np.int32)


def fit_lasso_cd(X, y, alpha=15.0, n_iter=120):
    """Coordinate-descent L1 Lasso on standardized X, centered y."""
    n, d = X.shape
    w = np.zeros(d, dtype=np.float64)
    r = y.copy()
    col_norm2 = np.sum(X * X, axis=0)
    for _ in range(n_iter):
        for j in range(d):
            if col_norm2[j] < 1e-12:
                continue
            r += X[:, j] * w[j]
            rho = float(np.dot(X[:, j], r))
            if rho > alpha * n:
                w[j] = (rho - alpha * n) / col_norm2[j]
            elif rho < -alpha * n:
                w[j] = (rho + alpha * n) / col_norm2[j]
            else:
                w[j] = 0.0
            r -= X[:, j] * w[j]
    return w


def fit_ridge(X, y, lam=25.0):
    d = X.shape[1]
    A = X.T @ X + lam * np.eye(d)
    return np.linalg.solve(A, X.T @ y)


def grouped_cv_evaluate(X, y, groups, n_folds=5, lam=25.0):
    uniq = np.unique(groups)
    preds = np.zeros_like(y)
    fold_ids = np.arange(len(uniq)) % n_folds
    perm_imp = np.zeros(X.shape[1], dtype=np.float64)
    rng = np.random.RandomState(42)

    for f in range(n_folds):
        val_g = set(uniq[fold_ids == f].tolist())
        val_mask = np.array([g in val_g for g in groups])
        tr_mask = ~val_mask
        if np.sum(tr_mask) < 5 or np.sum(val_mask) < 2:
            continue
        mu = X[tr_mask].mean(axis=0)
        sd = X[tr_mask].std(axis=0)
        sd[sd < 1e-8] = 1.0
        Xtr = (X[tr_mask] - mu) / sd
        Xva = (X[val_mask] - mu) / sd
        y_mu = y[tr_mask].mean()
        w = fit_ridge(Xtr, y[tr_mask] - y_mu, lam=lam)
        p_base = y_mu + Xva @ w
        preds[val_mask] = p_base
        mse_base = float(np.mean((y[val_mask] - p_base) ** 2))
        for j in range(X.shape[1]):
            if abs(w[j]) < 1e-6:
                continue
            Xperm = Xva.copy()
            Xperm[:, j] = rng.permutation(Xperm[:, j])
            mse_p = float(np.mean((y[val_mask] - (y_mu + Xperm @ w)) ** 2))
            perm_imp[j] += (mse_p - mse_base) / n_folds

    ss_res = float(np.sum((y - preds) ** 2))
    ss_tot = float(np.sum((y - y.mean()) ** 2)) + 1e-12
    r2 = 1.0 - ss_res / ss_tot
    return r2, preds, perm_imp


def main():
    paths = []
    for arg in sys.argv[1:]:
        paths.extend(glob.glob(arg))
    if not paths:
        paths = glob.glob("/tmp/macro_1650_s*.tel")
    if not paths:
        print("No telemetry files found.")
        sys.exit(1)

    X, Q, groups = load_macro_data(paths)
    n, d = X.shape
    print(f"Loaded {n} macro checkpoints across {len(np.unique(groups))} games ({d} features).")
    if n < 15:
        print("Too few samples for CV.")
        sys.exit(1)

    # Clip extreme crash outliers so regression reflects normal strategic tradeoffs
    adv = np.clip(Q - Q[:, [0]], -2500.0, 2500.0)
    oracle_gain = np.mean(np.max(adv, axis=1))
    print(f"Mean 30-turn Oracle Macro Lift over default: +{oracle_gain:.1f} pts/checkpoint\n")

    mu_all = X.mean(axis=0)
    sd_all = X.std(axis=0)
    sd_all[sd_all < 1e-8] = 1.0
    Xz = (X - mu_all) / sd_all

    for k in range(1, 5):
        y = adv[:, k]
        pos_rate = 100.0 * float(np.mean(y > 50.0))
        mean_adv = float(np.mean(y))
        r2, preds, perm_imp = grouped_cv_evaluate(X, y, groups, n_folds=5, lam=40.0)
        w_lasso = fit_lasso_cd(Xz, y - y.mean(), alpha=float(np.std(y)) * 0.12)
        # Rank by combined |pearson_r| and positive permutation importance
        corrs = np.zeros(d)
        for j in range(d):
            if np.std(X[:, j]) > 1e-8 and np.std(y) > 1e-8:
                corrs[j] = float(np.corrcoef(X[:, j], y)[0, 1])
        order = np.argsort(-(np.maximum(perm_imp, 0.0) / (np.var(y) + 1e-9) + 0.5 * np.abs(corrs)))
        print(f"=== Strategy {k}: {STRAT_NAMES[k]} ===")
        print(f"  Mean Adv vs Default: {mean_adv:+.1f} pts | Beats Default (>+50): {pos_rate:.1f}% | 5-Fold Grouped-CV R2: {r2:+.3f}")
        print(f"  Top Predictive Features (L1-Lasso + Grouped-CV Permutation Importance):")
        for rank, j in enumerate(order[:8], 1):
            print(f"    {rank}. {FEAT_NAMES[j]:26s} | r={corrs[j]:+.3f} | lasso_w={w_lasso[j]:+7.1f} | perm_dMSE={perm_imp[j]:+9.1f}")
        print()


if __name__ == "__main__":
    main()
