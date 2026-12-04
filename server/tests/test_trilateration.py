import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from eval_ranging import analyse  # noqa: E402
from trilateration import locate  # noqa: E402

ANCHORS = np.array([[0.0, 0.0], [6.0, 0.0], [3.0, 5.0]])


def test_exact_distances():
    truth = np.array([2.0, 1.5])
    d = np.linalg.norm(ANCHORS - truth, axis=1)
    pos, rms = locate(ANCHORS, d)
    assert np.allclose(pos, truth, atol=1e-3)
    assert rms < 1e-3


def test_noisy_distances():
    rng = np.random.default_rng(0)
    truth = np.array([4.0, 3.0])
    errs = []
    for _ in range(200):
        d = np.linalg.norm(ANCHORS - truth, axis=1) + rng.normal(0, 0.3, 3)
        pos, _ = locate(ANCHORS, d)
        errs.append(np.linalg.norm(pos - truth))
    assert np.median(errs) < 0.5


def test_calibration():
    rows = []
    for true in (1.0, 2.0, 4.0):
        for _ in range(10):
            rows.append({"anchor": "A1", "true_m": true, "dist_cm": (true * 1.1 + 0.5) * 100})
    _, a, b = analyse(rows, "A1")
    assert abs(a * (2.0 * 1.1 + 0.5) + b - 2.0) < 1e-6
