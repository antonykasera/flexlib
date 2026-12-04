"""Writes R2, R3 and R5, converted, to bench/models/ for the bench, R2 with
its step function, then all three again with weights in rows.

    build/nn-venv/bin/python test/nn/bench_models.py bench/models

Copyright (c) 2026 Antony Kasera
SPDX-License-Identifier: Apache-2.0
"""

import sys
import tempfile
from pathlib import Path

import numpy as np

import check
import fnn_tflite

MODELS = (("r2", check.net_r2, 2, True, False), ("r3", check.net_r3, 3, False, False),
          ("r5", check.net_r5, 5, False, False),
          ("r2_rows", check.net_r2, 2, False, True),
          ("r3_rows", check.net_r3, 3, False, True),
          ("r5_rows", check.net_r5, 5, False, True))


def write(out_dir):
    out = Path(out_dir)
    with tempfile.TemporaryDirectory() as tmp:
        for name, make, seed, stream, rows in MODELS:
            path = Path(tmp) / f"{name}.tflite"
            path.write_bytes(make(np.random.default_rng(seed)))
            fnn_tflite.convert(path, out, name, stream=stream, rows=rows)


def stale(out_dir):
    with tempfile.TemporaryDirectory() as tmp:
        write(tmp)
        return [p.name for p in sorted(Path(tmp).glob("*.[ch]"))
                if not (Path(out_dir) / p.name).exists() or
                (Path(out_dir) / p.name).read_text() != p.read_text()]


if __name__ == "__main__":
    write(sys.argv[1] if len(sys.argv) > 1 else "bench/models")
