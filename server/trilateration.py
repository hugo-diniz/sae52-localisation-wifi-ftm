"""Trilatération 2D par moindres carrés (Gauss-Newton)."""
from __future__ import annotations

import numpy as np


def linear_estimate(anchors: np.ndarray, dists: np.ndarray) -> np.ndarray:
    """Solution fermée : on soustrait l'équation de la 1re ancre aux autres.

    anchors : (n, 2) positions, dists : (n,) distances. Il faut n >= 3.
    """
    x0, y0 = anchors[0]
    d0 = dists[0]
    A = 2 * (anchors[1:] - anchors[0])
    b = (d0**2 - dists[1:] ** 2
         + np.sum(anchors[1:] ** 2, axis=1) - (x0**2 + y0**2))
    sol, *_ = np.linalg.lstsq(A, b, rcond=None)
    return sol


def refine(anchors: np.ndarray, dists: np.ndarray, start: np.ndarray,
           iterations: int = 20) -> tuple[np.ndarray, float]:
    """Affine la position en minimisant sum (||p - a_i|| - d_i)^2.

    Retourne (position, résidu RMS en mètres).
    """
    p = start.astype(float).copy()
    for _ in range(iterations):
        diff = p - anchors
        r = np.linalg.norm(diff, axis=1)
        r = np.where(r < 1e-9, 1e-9, r)
        J = diff / r[:, None]
        res = r - dists
        step, *_ = np.linalg.lstsq(J, -res, rcond=None)
        p += step
        if np.linalg.norm(step) < 1e-4:
            break
    rms = float(np.sqrt(np.mean((np.linalg.norm(p - anchors, axis=1) - dists) ** 2)))
    return p, rms


def locate(anchors: np.ndarray, dists: np.ndarray) -> tuple[np.ndarray, float]:
    if len(anchors) < 3:
        raise ValueError("Il faut au moins 3 ancres pour une position 2D")
    return refine(anchors, dists, linear_estimate(anchors, dists))
