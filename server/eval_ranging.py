"""Étape 3 – Évaluer la précision du ranging FTM.

Protocole : placer le tag à des distances réelles connues (1 m, 2 m, 4 m…) d'une
ancre, et enregistrer ~100 mesures par point avec `locator.py --log`. Ajouter
ensuite une colonne `true_m` au CSV avec la distance réelle de chaque ligne.

Usage :
    python eval_ranging.py mesures.csv --anchor A1
Le CSV doit contenir les colonnes : anchor, dist_cm, true_m
Affiche, par distance réelle, le biais, l'écart-type et le RMSE, puis la
régression linéaire à reporter dans config.yaml (calibration a, b).
"""
from __future__ import annotations

import argparse
import csv
from collections import defaultdict

import numpy as np


def analyse(rows: list[dict], anchor: str | None = None):
    groups: dict[float, list[float]] = defaultdict(list)
    for r in rows:
        if anchor and r["anchor"] != anchor:
            continue
        groups[float(r["true_m"])].append(float(r["dist_cm"]) / 100.0)

    stats = []
    for true in sorted(groups):
        m = np.array(groups[true])
        err = m - true
        stats.append({"true_m": true, "n": len(m), "mean_m": m.mean(),
                      "bias_m": err.mean(), "std_m": m.std(ddof=1) if len(m) > 1 else 0.0,
                      "rmse_m": float(np.sqrt(np.mean(err**2)))})

    measured = np.concatenate([groups[t] for t in sorted(groups)])
    truth = np.concatenate([[t] * len(groups[t]) for t in sorted(groups)])
    # calibration : truth ≈ a * measured + b
    a, b = np.polyfit(measured, truth, 1)
    return stats, float(a), float(b)


def main() -> None:
    p = argparse.ArgumentParser()
    p.add_argument("csv")
    p.add_argument("--anchor")
    args = p.parse_args()
    with open(args.csv, encoding="utf-8") as f:
        rows = [r for r in csv.DictReader(f) if r.get("true_m")]
    stats, a, b = analyse(rows, args.anchor)
    print(f"{'réel (m)':>9} {'n':>5} {'moyenne':>9} {'biais':>8} {'σ':>7} {'RMSE':>7}")
    for s in stats:
        print(f"{s['true_m']:9.2f} {s['n']:5d} {s['mean_m']:9.3f} {s['bias_m']:8.3f} "
              f"{s['std_m']:7.3f} {s['rmse_m']:7.3f}")
    print(f"\nCalibration à reporter dans config.yaml : a = {a:.4f}, b = {b:.4f}")


if __name__ == "__main__":
    main()
