"""Runs small models in the TFLite interpreter and the same arithmetic through
flexnn, and checks that they agree in the rounding mode TFLite uses for each."""

import ctypes
import math
import os
import re
import subprocess
import sys
from pathlib import Path

import numpy as np

import tfl

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "nn" / "tools"))
import fnn_tflite  # noqa: E402

MODES = ("FNN_ROUND_UP", "FNN_ROUND_AWAY", "FNN_ROUND_GEMMLOWP", "FNN_ROUND_TFLITE")
AWAY, GEMMLOWP, TFLITE = 1, 2, 3
RELU, RELU6 = 1, 3
UNARY = ctypes.CFUNCTYPE(ctypes.c_double, ctypes.c_double)


class Out(ctypes.Structure):
    _fields_ = [("zp", ctypes.c_int32), ("lo", ctypes.c_int32), ("hi", ctypes.c_int32)]


def load(libdir):
    libs = []
    for m in range(len(MODES)):
        lib = ctypes.CDLL(str(Path(libdir) / f"libfnn{m}.so"))
        lib.fnn_quant_from_scale.argtypes = [
            ctypes.c_double, ctypes.POINTER(ctypes.c_int32),
            ctypes.POINTER(ctypes.c_int8)]
        lib.shim_requant_s8.argtypes = [ctypes.c_int32] * 6
        lib.shim_requant_s8.restype = ctypes.c_int8
        lib.shim_dense_s8.argtypes = [
            ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint32,
            ctypes.c_uint32, ctypes.c_void_p, ctypes.c_int32, ctypes.c_double,
            ctypes.c_int32, ctypes.c_int32, ctypes.c_int32, ctypes.c_uint32,
            ctypes.c_void_p, ctypes.c_void_p]
        lib.fnn_mean_quant.argtypes = [ctypes.c_double, ctypes.c_uint32,
                                       ctypes.POINTER(ctypes.c_int32),
                                       ctypes.POINTER(ctypes.c_int8)]
        lib.fnn_add_init.argtypes = [ctypes.c_void_p, ctypes.c_double, ctypes.c_int32,
                                     ctypes.c_double, ctypes.c_int32, ctypes.c_double, Out]
        lib.fnn_lut_s8_build.argtypes = [
            UNARY, ctypes.c_double, ctypes.c_int32, ctypes.c_double,
            ctypes.c_int32, ctypes.c_void_p]
        lib.fnn_lut_s8.argtypes = [ctypes.c_void_p] * 2 + [
            ctypes.c_uint32, ctypes.c_void_p]
        lib.fnn_softmax_s8_build.argtypes = [
            ctypes.c_double, ctypes.c_double, ctypes.c_void_p]
        lib.fnn_softmax_s8.argtypes = [ctypes.c_void_p] * 2 + [
            ctypes.c_uint32, ctypes.c_void_p]
        lib.fnn_argmax_s8.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
        lib.fnn_dense_pack_s8.argtypes = [ctypes.c_void_p, ctypes.c_uint32,
                                          ctypes.c_uint32, ctypes.c_void_p]
        for f in (lib.fnn_conv_pack_s4, lib.fnn_conv_pack_s2):
            f.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32,
                          ctypes.c_void_p]
        for f in (lib.fnn_quantize_f32_s8, lib.fnn_quantize_q15_s8):
            f.argtypes = [ctypes.c_void_p] * 2 + [ctypes.c_uint32] + [
                ctypes.c_int32] * 3
        lib.fnn_dequantize_s8_f32.argtypes = [ctypes.c_void_p] * 2 + [
            ctypes.c_uint32, ctypes.c_float, ctypes.c_int32]
        lib.fnn_argmax_s8.restype = ctypes.c_uint32
        lib.shim_conv_s8.argtypes = [ctypes.c_void_p] * 5 + [
            ctypes.c_int32, ctypes.c_void_p, ctypes.c_uint32] + [
            ctypes.c_int32] * 3 + [ctypes.c_uint32] + [ctypes.c_void_p] * 3
        lib.shim_dwconv_s8.argtypes = [ctypes.c_void_p] * 4 + [
            ctypes.c_int32, ctypes.c_void_p, ctypes.c_uint32] + [
            ctypes.c_int32] * 3 + [ctypes.c_void_p] * 2
        lib.shim_pool_s8.argtypes = [ctypes.c_void_p] * 2 + [ctypes.c_int] + [
            ctypes.c_int32] * 2 + [ctypes.c_void_p]
        lib.shim_mean_s8.argtypes = [ctypes.c_void_p] + [ctypes.c_uint32] * 3 + [
            ctypes.c_int32, ctypes.c_double, ctypes.c_int32, ctypes.c_void_p]
        lib.shim_add_s8.argtypes = [ctypes.c_void_p] * 2 + [
            ctypes.c_uint32, ctypes.c_double, ctypes.c_int32, ctypes.c_double,
            ctypes.c_int32, ctypes.c_double] + [ctypes.c_int32] * 3 + [
            ctypes.c_void_p]
        lib.fnn_concat_s8.argtypes = [ctypes.c_void_p] * 2 + [
            ctypes.c_uint32] * 2 + [ctypes.c_void_p]
        assert lib.shim_rounding() == m, f"libfnn{m}.so is mode {lib.shim_rounding()}"
        libs.append(lib)
    return libs


def tfl_round(v):
    return int(np.sign(v) * np.floor(abs(v) + 0.5))


def act_range(act, s_out, zy):
    """The int8 clamp TFLite's CalculateActivationRangeQuantized gives."""
    f32 = np.float32
    lo, hi = -128, 127
    if act in (RELU, RELU6):
        lo = max(lo, zy)
    if act == RELU6:
        hi = min(hi, zy + tfl_round(float(f32(6.0) / f32(s_out))))
    return lo, hi


def case_fc_requant(libs, s_in, s_w, s_out, zx, zy, step, act=0, n=16):
    """A fully connected layer with one input and weights of 1. Each output is
    then x - zx + bias requantised, for every int8 x and n biases."""
    bias = np.array([step * (j - n // 2) for j in range(n)], np.int32)
    m = tfl.Model()
    x = m.tensor("x", [1, 1], tfl.INT8, scale=s_in, zp=zx)
    w = m.tensor("w", [n, 1], tfl.INT8, scale=s_w, zp=0, data=np.ones((n, 1)))
    b = m.tensor("b", [n], tfl.INT32, scale=float(np.float32(s_in) * np.float32(s_w)),
                 zp=0, data=bias)
    y = m.tensor("y", [1, n], tfl.INT8, scale=s_out, zp=zy)
    m.op("FULLY_CONNECTED", [x, w, b], [y], FusedActivationFunction=act)
    xs = list(range(-128, 128))
    got = tfl.run_reference(m.build(), [np.array([[v]], np.int8) for v in xs])

    eff = float(np.float32(s_in)) * float(np.float32(s_w)) / float(np.float32(s_out))
    lo, hi = act_range(act, s_out, zy)
    bad = []
    for lib in libs:
        mult, rsh = ctypes.c_int32(), ctypes.c_int8()
        assert lib.fnn_quant_from_scale(eff, ctypes.byref(mult), ctypes.byref(rsh)) == 0
        wrong = 0
        for xv, out in zip(xs, got):
            for j in range(n):
                acc = xv - zx + int(bias[j])
                v = lib.shim_requant_s8(acc, mult.value, rsh.value, zy, lo, hi)
                wrong += v != int(out[0, j])
        bad.append(wrong)
    name = (f"fully connected, scale {eff:.6g}, zero points {zx} / {zy}"
            + {0: "", RELU: ", ReLU", RELU6: ", ReLU6"}[act])
    return name, 256 * n, bad


def case_dense(libs, n_in, n_out, act, seed, runs=200):
    """A fully connected layer with random weights, biases and zero points,
    in both weight layouts."""
    rng = np.random.default_rng(seed)
    s_in, s_w, s_out = 0.05, 0.004, 0.25
    zx, zy = int(rng.integers(-128, 128)), int(rng.integers(-128, 128))
    w = rng.integers(-127, 128, (n_out, n_in), dtype=np.int8)
    bias = rng.integers(-20000, 20000, n_out, dtype=np.int32)
    m = tfl.Model()
    x = m.tensor("x", [1, n_in], tfl.INT8, scale=s_in, zp=zx)
    wt = m.tensor("w", [n_out, n_in], tfl.INT8, scale=s_w, zp=0, data=w)
    b = m.tensor("b", [n_out], tfl.INT32,
                 scale=float(np.float32(s_in) * np.float32(s_w)), zp=0, data=bias)
    y = m.tensor("y", [1, n_out], tfl.INT8, scale=s_out, zp=zy)
    m.op("FULLY_CONNECTED", [x, wt, b], [y], FusedActivationFunction=act)
    xs = [rng.integers(-128, 128, (1, n_in), dtype=np.int8) for _ in range(runs)]
    got = tfl.run_reference(m.build(), xs)

    eff = float(np.float32(s_in)) * float(np.float32(s_w)) / float(np.float32(s_out))
    lo, hi = act_range(act, s_out, zy)
    wc = np.ascontiguousarray(w)
    packed = np.zeros(n_in * n_out, np.int8)
    bf = np.zeros(n_out, np.int32)
    out = np.zeros(n_out, np.int8)
    bad = []
    for lib in libs:
        wrong = 0
        for use_packed in (0, 1):
            for xv, ref in zip(xs, got):
                xc = np.ascontiguousarray(xv[0])
                lib.shim_dense_s8(xc.ctypes.data, wc.ctypes.data, packed.ctypes.data,
                                  n_in, n_out, bias.ctypes.data, zx, eff, zy, lo, hi,
                                  use_packed, bf.ctypes.data, out.ctypes.data)
                wrong += int(np.count_nonzero(out != ref[0]))
        bad.append(wrong)
    name = (f"fully connected {n_in} -> {n_out}, zero points {zx} / {zy}"
            + {0: "", RELU: ", ReLU", RELU6: ", ReLU6"}[act])
    return name, 2 * runs * n_out, bad


def case_conv(libs, ih, iw, ic, oc, kh, kw, s, same, act, per_channel, seed,
              runs=20):
    """CONV_2D with random weights, in both weight layouts."""
    rng = np.random.default_rng(seed)
    s_in, s_out = 0.05, 0.25
    s_w = (rng.uniform(0.5, 1.5, oc) * 0.004 if per_channel
           else np.array([0.004])).astype(np.float32)
    zx, zy = int(rng.integers(-128, 128)), int(rng.integers(-128, 128))
    w = rng.integers(-127, 128, (oc, kh, kw, ic), dtype=np.int8)
    bias = rng.integers(-20000, 20000, oc, dtype=np.int32)
    if same:
        oh, ow = -(-ih // s), -(-iw // s)
        pt = max((oh - 1) * s + kh - ih, 0) // 2
        pl = max((ow - 1) * s + kw - iw, 0) // 2
    else:
        oh, ow, pt, pl = (ih - kh) // s + 1, (iw - kw) // s + 1, 0, 0
    m = tfl.Model()
    x = m.tensor("x", [1, ih, iw, ic], tfl.INT8, scale=s_in, zp=zx)
    wt = m.tensor("w", [oc, kh, kw, ic], tfl.INT8, scale=list(s_w),
                  zp=[0] * len(s_w), data=w)
    bscale = [float(np.float32(s_in) * v) for v in s_w]
    b = m.tensor("b", [oc], tfl.INT32, scale=bscale, zp=[0] * len(s_w), data=bias)
    y = m.tensor("y", [1, oh, ow, oc], tfl.INT8, scale=s_out, zp=zy)
    m.op("CONV_2D", [x, wt, b], [y], Padding=0 if same else 1, StrideW=s,
         StrideH=s, FusedActivationFunction=act)
    xs = [rng.integers(-128, 128, (1, ih, iw, ic), dtype=np.int8)
          for _ in range(runs)]
    got = tfl.run_reference(m.build(), xs)
    scales = np.array([float(np.float32(s_in)) * float(v) / float(np.float32(s_out))
                       for v in s_w])
    lo, hi = act_range(act, s_out, zy)
    dims = np.array([ih, iw, ic, oh, ow, oc, kh, kw, s, s, pt, pl], np.uint32)
    wc = np.ascontiguousarray(w)
    packed = np.zeros(w.size, np.int8)
    bf = np.zeros(oc, np.int32)
    scratch = np.zeros(kh * kw * ic, np.int8)
    out = np.zeros(oh * ow * oc, np.int8)
    bad = []
    for lib in libs:
        wrong = 0
        for use_packed in (0, 1):
            for xv, ref in zip(xs, got):
                xc = np.ascontiguousarray(xv.reshape(-1))
                out[:] = 0
                lib.shim_conv_s8(xc.ctypes.data, wc.ctypes.data, packed.ctypes.data,
                                 dims.ctypes.data, bias.ctypes.data, zx,
                                 scales.ctypes.data, len(scales), zy, lo, hi,
                                 use_packed, bf.ctypes.data, scratch.ctypes.data,
                                 out.ctypes.data)
                wrong += int(np.count_nonzero(out != ref.reshape(-1)))
        bad.append(wrong)
    name = (f"conv {kh}x{kw} stride {s}, {ih}x{iw}x{ic} -> {oh}x{ow}x{oc}"
            + (", SAME" if same else "") + {0: "", RELU: ", ReLU", RELU6: ", ReLU6"}[act]
            + (", per channel" if per_channel else ""))
    return name, 2 * runs * oh * ow * oc, bad


def case_dwconv(libs, ih, iw, ic, mult, kh, kw, s, same, act, per_channel, seed,
                runs=20):
    """DEPTHWISE_CONV_2D with random weights."""
    rng = np.random.default_rng(seed)
    oc = ic * mult
    s_in, s_out = 0.05, 0.1
    s_w = (rng.uniform(0.5, 1.5, oc) * 0.004 if per_channel
           else np.array([0.004])).astype(np.float32)
    zx, zy = int(rng.integers(-128, 128)), int(rng.integers(-128, 128))
    w = rng.integers(-127, 128, (1, kh, kw, oc), dtype=np.int8)
    bias = rng.integers(-2000, 2000, oc, dtype=np.int32)
    if same:
        oh, ow = -(-ih // s), -(-iw // s)
        pt = max((oh - 1) * s + kh - ih, 0) // 2
        pl = max((ow - 1) * s + kw - iw, 0) // 2
    else:
        oh, ow, pt, pl = (ih - kh) // s + 1, (iw - kw) // s + 1, 0, 0
    m = tfl.Model()
    x = m.tensor("x", [1, ih, iw, ic], tfl.INT8, scale=s_in, zp=zx)
    wt = m.tensor("w", [1, kh, kw, oc], tfl.INT8, scale=list(s_w),
                  zp=[0] * len(s_w), axis=3, data=w)
    bscale = [float(np.float32(s_in) * v) for v in s_w]
    b = m.tensor("b", [oc], tfl.INT32, scale=bscale, zp=[0] * len(s_w), data=bias)
    y = m.tensor("y", [1, oh, ow, oc], tfl.INT8, scale=s_out, zp=zy)
    m.op("DEPTHWISE_CONV_2D", [x, wt, b], [y], Padding=0 if same else 1,
         StrideW=s, StrideH=s, DepthMultiplier=mult, FusedActivationFunction=act)
    xs = [rng.integers(-128, 128, (1, ih, iw, ic), dtype=np.int8)
          for _ in range(runs)]
    got = tfl.run_reference(m.build(), xs)
    scales = np.array([float(np.float32(s_in)) * float(v) / float(np.float32(s_out))
                       for v in s_w])
    lo, hi = act_range(act, s_out, zy)
    dims = np.array([ih, iw, ic, oh, ow, oc, kh, kw, s, s, pt, pl], np.uint32)
    wc = np.ascontiguousarray(w.reshape(-1))
    bf = np.zeros(oc, np.int32)
    out = np.zeros(oh * ow * oc, np.int8)
    bad = []
    for lib in libs:
        wrong = 0
        for xv, ref in zip(xs, got):
            xc = np.ascontiguousarray(xv.reshape(-1))
            out[:] = 0
            lib.shim_dwconv_s8(xc.ctypes.data, wc.ctypes.data, dims.ctypes.data,
                               bias.ctypes.data, zx, scales.ctypes.data, len(scales),
                               zy, lo, hi, bf.ctypes.data, out.ctypes.data)
            wrong += int(np.count_nonzero(out != ref.reshape(-1)))
        bad.append(wrong)
    name = (f"depthwise {kh}x{kw} stride {s}, {ih}x{iw}x{ic} -> {oh}x{ow}x{oc}"
            + (", SAME" if same else "") + {0: "", RELU: ", ReLU", RELU6: ", ReLU6"}[act]
            + (", per channel" if per_channel else ""))
    return name, runs * oh * ow * oc, bad


def case_pool(libs, op, ih, iw, c, kh, kw, s, same, act, seed, runs=20):
    """MAX_POOL_2D or AVERAGE_POOL_2D on random inputs."""
    rng = np.random.default_rng(seed)
    scale, zp = 0.05, int(rng.integers(-128, 128))
    if same:
        oh, ow = -(-ih // s), -(-iw // s)
        pt = max((oh - 1) * s + kh - ih, 0) // 2
        pl = max((ow - 1) * s + kw - iw, 0) // 2
    else:
        oh, ow, pt, pl = (ih - kh) // s + 1, (iw - kw) // s + 1, 0, 0
    m = tfl.Model()
    x = m.tensor("x", [1, ih, iw, c], tfl.INT8, scale=scale, zp=zp)
    y = m.tensor("y", [1, oh, ow, c], tfl.INT8, scale=scale, zp=zp)
    m.op(op, [x], [y], Padding=0 if same else 1, StrideW=s, StrideH=s,
         FilterWidth=kw, FilterHeight=kh, FusedActivationFunction=act)
    xs = [rng.integers(-128, 128, (1, ih, iw, c), dtype=np.int8)
          for _ in range(runs)]
    got = tfl.run_reference(m.build(), xs)
    lo, hi = act_range(act, scale, zp)
    dims = np.array([ih, iw, c, oh, ow, kh, kw, s, s, pt, pl], np.uint32)
    out = np.zeros(oh * ow * c, np.int8)
    bad = []
    for lib in libs:
        wrong = 0
        for xv, ref in zip(xs, got):
            xc = np.ascontiguousarray(xv.reshape(-1))
            out[:] = 0
            lib.shim_pool_s8(xc.ctypes.data, dims.ctypes.data,
                             int(op == "AVERAGE_POOL_2D"), lo, hi, out.ctypes.data)
            wrong += int(np.count_nonzero(out != ref.reshape(-1)))
        bad.append(wrong)
    name = ({"MAX_POOL_2D": "max", "AVERAGE_POOL_2D": "average"}[op]
            + f" pool {kh}x{kw} stride {s}, {ih}x{iw}x{c} -> {oh}x{ow}x{c}"
            + (", SAME" if same else "") + {0: "", RELU: ", ReLU", RELU6: ", ReLU6"}[act])
    return name, runs * oh * ow * c, bad


def case_mean(libs, h, w, c, s_in, s_out, seed, runs=50):
    """MEAN over height and width, with keep_dims."""
    rng = np.random.default_rng(seed)
    zx, zy = int(rng.integers(-128, 128)), int(rng.integers(-128, 128))
    if s_in == s_out:
        zy = zx
    m = tfl.Model()
    x = m.tensor("x", [1, h, w, c], tfl.INT8, scale=s_in, zp=zx)
    axes = m.tensor("axes", [2], tfl.INT32, data=[1, 2])
    y = m.tensor("y", [1, 1, 1, c], tfl.INT8, scale=s_out, zp=zy)
    m.op("MEAN", [x, axes], [y])
    xs = [rng.integers(-128, 128, (1, h, w, c), dtype=np.int8)
          for _ in range(runs)]
    got = tfl.run_reference(m.build(), xs)
    scale = float(np.float32(s_in)) / float(np.float32(s_out))
    out = np.zeros(c, np.int8)
    bad = []
    for lib in libs:
        wrong = 0
        for xv, ref in zip(xs, got):
            xc = np.ascontiguousarray(xv.reshape(-1))
            out[:] = 0
            lib.shim_mean_s8(xc.ctypes.data, h, w, c, zx, scale, zy, out.ctypes.data)
            wrong += int(np.count_nonzero(out != ref.reshape(-1)))
        bad.append(wrong)
    name = f"mean of {h}x{w}x{c}, scales {s_in:g} / {s_out:g}"
    return name, runs * c, bad


def case_add(libs, shape, s1, s2, sy, act, seed, runs=20):
    """ADD of two tensors of the same shape."""
    rng = np.random.default_rng(seed)
    z1, z2, zy = (int(v) for v in rng.integers(-128, 128, 3))
    m = tfl.Model()
    a = m.tensor("a", shape, tfl.INT8, scale=s1, zp=z1)
    b = m.tensor("b", shape, tfl.INT8, scale=s2, zp=z2)
    y = m.tensor("y", shape, tfl.INT8, scale=sy, zp=zy)
    m.op("ADD", [a, b], [y], FusedActivationFunction=act)
    blob = m.build(inputs=[a, b], outputs=[y])
    feeds = [(rng.integers(-128, 128, shape, dtype=np.int8),
              rng.integers(-128, 128, shape, dtype=np.int8)) for _ in range(runs)]
    got = tfl.run_reference(blob, feeds)
    f = [float(np.float32(v)) for v in (s1, s2, sy)]
    lo, hi = act_range(act, sy, zy)
    n = int(np.prod(shape))
    out = np.zeros(n, np.int8)
    bad = []
    for lib in libs:
        wrong = 0
        for (xa, xb), ref in zip(feeds, got):
            ca, cb = (np.ascontiguousarray(v.reshape(-1)) for v in (xa, xb))
            out[:] = 0
            lib.shim_add_s8(ca.ctypes.data, cb.ctypes.data, n, f[0], z1, f[1], z2,
                            f[2], zy, lo, hi, out.ctypes.data)
            wrong += int(np.count_nonzero(out != ref.reshape(-1)))
        bad.append(wrong)
    name = (f"add {'x'.join(map(str, shape[1:]))}, scales {s1:g} + {s2:g} -> {sy:g}"
            + {0: "", RELU: ", ReLU", RELU6: ", ReLU6"}[act])
    return name, runs * n, bad


def case_concat(libs, shapes, axis, seed, runs=10):
    """CONCATENATION of tensors at one scale and zero point."""
    rng = np.random.default_rng(seed)
    zp = int(rng.integers(-128, 128))
    m = tfl.Model()
    ins = [m.tensor(f"x{i}", s, tfl.INT8, scale=0.05, zp=zp)
           for i, s in enumerate(shapes)]
    oshape = list(shapes[0])
    oshape[axis] = sum(s[axis] for s in shapes)
    y = m.tensor("y", oshape, tfl.INT8, scale=0.05, zp=zp)
    m.op("CONCATENATION", ins, [y], Axis=axis)
    blob = m.build(inputs=ins, outputs=[y])
    feeds = [tuple(rng.integers(-128, 128, s, dtype=np.int8) for s in shapes)
             for _ in range(runs)]
    got = tfl.run_reference(blob, feeds)
    outer = int(np.prod(oshape[:axis]))
    lens = (ctypes.c_uint32 * len(shapes))(*[int(np.prod(s[axis:])) for s in shapes])
    out = np.zeros(int(np.prod(oshape)), np.int8)
    bad = []
    for lib in libs:
        wrong = 0
        for xs, ref in zip(feeds, got):
            cs = [np.ascontiguousarray(v.reshape(-1)) for v in xs]
            ptrs = (ctypes.c_void_p * len(cs))(*[c.ctypes.data for c in cs])
            out[:] = 0
            lib.fnn_concat_s8(ptrs, lens, len(cs), outer, out.ctypes.data)
            wrong += int(np.count_nonzero(out != ref.reshape(-1)))
        bad.append(wrong)
    name = (f"concat {' + '.join('x'.join(map(str, s[1:])) for s in shapes)}"
            f" on axis {axis}")
    return name, runs * out.size, bad


# The reference models made of fully connected layers. Each layer gives its
# inputs, outputs and fused activation, and the flag adds a softmax at the end.
MODELS = (
    ("R0, XOR MLP 2 -> 4 -> 1", ((2, 4, RELU), (4, 1, 0)), False),
    ("R1, MLP 64 -> 32 -> 16 -> 4, softmax",
     ((64, 32, RELU), (32, 16, RELU), (16, 4, 0)), True),
    ("R4, autoencoder 64 -> 32 -> 8 -> 32 -> 64",
     ((64, 32, RELU), (32, 8, RELU), (8, 32, RELU), (32, 64, 0)), False),
)


def build_model(layers, softmax, rng):
    """Writes a model of fully connected layers, and returns it with what the
    hand-built chain needs for each layer and the last layer's output scale."""
    f32 = np.float32
    m = tfl.Model()
    s_x, z_x = 0.05, int(rng.integers(-128, 128))
    x = m.tensor("x", [1, layers[0][0]], tfl.INT8, scale=s_x, zp=z_x)
    cur, plan = x, []
    for i, (n_in, n_out, act) in enumerate(layers):
        s_w = float(rng.uniform(0.002, 0.01))
        # an output scale that spreads the sums over most of int8
        s_y = s_x * s_w * 127.0 * math.sqrt(n_in) / 3.0
        z_y = -128 if act == RELU else int(rng.integers(-128, 128))
        w = rng.integers(-127, 128, (n_out, n_in), dtype=np.int8)
        bias = rng.integers(-2000, 2000, n_out, dtype=np.int32)
        wt = m.tensor(f"w{i}", [n_out, n_in], tfl.INT8, scale=s_w, zp=0, data=w)
        b = m.tensor(f"b{i}", [n_out], tfl.INT32,
                     scale=float(f32(s_x) * f32(s_w)), zp=0, data=bias)
        y = m.tensor(f"y{i}", [1, n_out], tfl.INT8, scale=s_y, zp=z_y)
        m.op("FULLY_CONNECTED", [cur, wt, b], [y], FusedActivationFunction=act)
        eff = float(f32(s_x)) * float(f32(s_w)) / float(f32(s_y))
        plan.append((np.ascontiguousarray(w), bias, z_x, eff, z_y)
                    + act_range(act, s_y, z_y))
        cur, s_x, z_x = y, s_y, z_y
    if softmax:
        out_t = m.tensor("p", [1, layers[-1][1]], tfl.INT8, scale=1.0 / 256.0, zp=-128)
        m.op("SOFTMAX", [cur], [out_t], Beta=1.0)
        cur = out_t
    return m.build(inputs=[x], outputs=[cur]), plan, s_x


def case_model(libs, name, layers, softmax, seed, runs=500):
    """A whole model in the interpreter against flexnn's layers chained by hand,
    each layer's output the next one's input."""
    rng = np.random.default_rng(seed)
    f32 = np.float32
    blob, plan, s_x = build_model(layers, softmax, rng)
    xs = [rng.integers(-128, 128, (1, layers[0][0]), dtype=np.int8)
          for _ in range(runs)]
    got = tfl.run_reference(blob, xs)
    tab = np.zeros(256, np.uint32)
    bad = []
    for lib in libs:
        if softmax:
            assert lib.fnn_softmax_s8_build(1.0, float(f32(s_x)), tab.ctypes.data) == 0
        wrong = 0
        for k, (xv, ref) in enumerate(zip(xs, got)):
            a = np.ascontiguousarray(xv[0])
            for w, bias, zx, eff, zy, lo, hi in plan:
                n_out, n_in = w.shape
                out = np.zeros(n_out, np.int8)
                packed = np.zeros(n_in * n_out, np.int8)
                bf = np.zeros(n_out, np.int32)
                lib.shim_dense_s8(a.ctypes.data, w.ctypes.data, packed.ctypes.data,
                                  n_in, n_out, bias.ctypes.data, zx, eff, zy, lo, hi,
                                  k % 2, bf.ctypes.data, out.ctypes.data)
                a = out
            if softmax:
                p = np.zeros(a.size, np.int8)
                lib.fnn_softmax_s8(a.ctypes.data, p.ctypes.data, a.size, tab.ctypes.data)
                a = p
            wrong += int(np.count_nonzero(a != ref[0]))
        bad.append(wrong)
    return name, runs * layers[-1][1], bad


def case_converted(name, layers, softmax, seed, out_dir, runs=500):
    """The same model through fnn_tflite: the generated C, built in each
    rounding mode, against the interpreter."""
    blob, _, _ = build_model(layers, softmax, np.random.default_rng(seed))
    path = Path(out_dir) / f"r{seed}.tflite"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(blob)
    cname, _ = fnn_tflite.convert(path, out_dir)
    bad = [fnn_tflite.check(path, out_dir, cname, mode, runs=runs, seed=seed)[1]
           for mode in ("up", "away", "gemmlowp", "tflite")]
    return name + ", converted", runs * layers[-1][1], bad


def case_reshape(out_dir, runs=500):
    """RESHAPE on both sides of a fully connected layer, as exporters write it,
    which the converter must turn into aliases of the same bytes."""
    rng = np.random.default_rng(97)
    m = tfl.Model()
    x = m.tensor("x", [1, 4, 16], tfl.INT8, scale=0.05, zp=-3)
    s1 = m.tensor("s1", [2], tfl.INT32, data=[1, 64])
    flat = m.tensor("flat", [1, 64], tfl.INT8, scale=0.05, zp=-3)
    w = m.tensor("w", [8, 64], tfl.INT8, scale=0.004, zp=0,
                 data=rng.integers(-127, 128, (8, 64), dtype=np.int8))
    b = m.tensor("b", [8], tfl.INT32, scale=float(np.float32(0.05) * np.float32(0.004)),
                 zp=0, data=rng.integers(-2000, 2000, 8, dtype=np.int32))
    h = m.tensor("h", [1, 8], tfl.INT8, scale=0.02, zp=-128)
    s2 = m.tensor("s2", [3], tfl.INT32, data=[1, 2, 4])
    y = m.tensor("y", [1, 2, 4], tfl.INT8, scale=0.02, zp=-128)
    m.op("RESHAPE", [x, s1], [flat])
    m.op("FULLY_CONNECTED", [flat, w, b], [h], FusedActivationFunction=RELU)
    m.op("RESHAPE", [h, s2], [y])
    path = Path(out_dir) / "reshape.tflite"
    path.write_bytes(m.build(inputs=[x], outputs=[y]))
    cname, _ = fnn_tflite.convert(path, out_dir)
    bad = [fnn_tflite.check(path, out_dir, cname, mode, runs=runs, seed=97)[1]
           for mode in ("up", "away", "gemmlowp", "tflite")]
    return "reshape -> fully connected 64 -> 8 -> reshape, converted", runs * 8, bad


def case_exported(path, out_dir, runs=500):
    """A model TensorFlow's converter wrote, through fnn_tflite."""
    cname, _ = fnn_tflite.convert(path, out_dir)
    n = 0
    bad = []
    for mode in ("up", "away", "gemmlowp", "tflite"):
        n, b = fnn_tflite.check(path, out_dir, cname, mode, runs=runs, seed=98)
        bad.append(b)
    return f"{Path(path).name}, exported by TensorFlow, converted", n, bad


def case_converter_arith(lib, lib_g, seed=99):
    """Compares the converter's multipliers, softmax and activation tables,
    clamps, mean and add setup, and packed weights with flexnn's own functions,
    and returns how many it compared and how many differ."""
    rng = np.random.default_rng(seed)
    scales = list(rng.uniform(0.0, 1.0, 50000) * 2.0 ** rng.integers(-40, 40, 50000))
    scales += [2.0 ** e for e in range(-40, 40)] + [0.0, 1.0 - 2.0 ** -53, 0.5]
    n = bad = 0
    mult, rsh = ctypes.c_int32(), ctypes.c_int8()
    for sc in scales:
        lib.fnn_quant_from_scale(float(sc), ctypes.byref(mult), ctypes.byref(rsh))
        n += 1
        bad += fnn_tflite.quantize_multiplier(float(sc)) != (mult.value, rsh.value)
    tab = np.zeros(256, np.uint32)
    for _ in range(200):
        beta, s_x = float(rng.uniform(0.1, 3.0)), float(rng.uniform(0.001, 0.5))
        for tflite, lb in ((False, lib), (True, lib_g)):
            lb.fnn_softmax_s8_build(beta, s_x, tab.ctypes.data)
            n += 1
            bad += (fnn_tflite.lower_softmax_table(beta * s_x, tflite) !=
                    [int(v) for v in tab])
    for _ in range(5000):
        act = int(rng.choice([0, RELU, 2, RELU6]))
        sc, zp = float(np.float32(rng.uniform(0.001, 0.2))), int(rng.integers(-128, 128))
        n += 1
        if act == 2:
            q = lambda f: zp + tfl_round(float(np.float32(f) / np.float32(sc)))
            want = (max(-128, q(-1.0)), min(127, q(1.0)))
        else:
            want = act_range(act, sc, zp)
        bad += fnn_tflite.act_range(act, sc, zp) != want
    for _ in range(3000):
        sc, h = float(rng.uniform(0.01, 4.0)), int(rng.integers(1, 64))
        lib.fnn_mean_quant(sc, h, ctypes.byref(mult), ctypes.byref(rsh))
        n += 1
        bad += fnn_tflite.mean_quant(sc, h) != (mult.value, rsh.value)
    add = Add()
    for k in range(3000):
        s1, s2 = (float(np.float32(v)) for v in rng.uniform(0.001, 1.0, 2))
        s2 = s1 if k % 5 == 0 else s2
        sy = float(np.float32((s1 + s2) * rng.uniform(0.05, 3.0)))
        want = fnn_tflite.add_quant(s1, s2, sy)
        for lib_mode, (m, sh) in ((lib, want[1]), (lib_g, want[0])):
            lib_mode.fnn_add_init(ctypes.byref(add), s1, 0, s2, 0, sy, Out(0, -128, 127))
            n += 1
            bad += (list(add.m), list(add.sh)) != (list(m), list(sh))
    for _ in range(2000):
        n_out, n_in = int(rng.integers(1, 40)), int(rng.integers(1, 70))
        w = rng.integers(-128, 128, (n_out, n_in), dtype=np.int8)
        got = np.zeros(n_out * n_in, np.int8)
        lib.fnn_dense_pack_s8(w.ctypes.data, n_in, n_out, got.ctypes.data)
        n += 1
        bad += fnn_tflite.pack_rows(w) != got.tolist()
    for k in range(2000):
        packed, lim = (fnn_tflite.PACK_S4, 7) if k % 2 else (fnn_tflite.PACK_S2, 1)
        n_out, n_in = int(rng.integers(1, 40)), int(rng.integers(1, 70))
        w = rng.integers(-lim, lim + 1, (n_out, n_in), dtype=np.int8)
        want = fnn_tflite.pack_sub(w, packed)
        got = np.zeros(len(want), np.uint32)
        f = lib.fnn_conv_pack_s4 if packed == fnn_tflite.PACK_S4 else lib.fnn_conv_pack_s2
        n += 1
        bad += f(w.ctypes.data, n_in, n_out, got.ctypes.data) != 0
        bad += want != got.view(np.int8)[:len(want)].tolist()
    tab = np.zeros(256, np.int8)
    funcs = [math.tanh, fnn_tflite.logistic, fnn_tflite.UNARY["HARD_SWISH"]]
    for k in range(300):
        f = funcs[k % 3]
        sx = float(np.float32(rng.uniform(0.005, 0.2)))
        sy = float(np.float32(rng.uniform(0.002, 0.1)))
        zx, zy = int(rng.integers(-128, 128)), int(rng.integers(-128, 128))
        lib.fnn_lut_s8_build(UNARY(f), sx, zx, sy, zy, tab.ctypes.data)
        n += 1
        bad += fnn_tflite.lut_table(f, sx, zx, sy, zy) != [int(v) for v in tab]
    return n, bad


def case_mcpu():
    """Returns the -mcpu values where the converter's layout choice disagrees
    with FX_HAVE_DSP from GCC."""
    root = Path(__file__).resolve().parents[2]
    wrong = []
    for core in fnn_tflite.DSP_CORES + fnn_tflite.PLAIN_CORES:
        for mcpu in (core, core + "+nodsp") if core in fnn_tflite.DSP_CORES else (core,):
            r = subprocess.run(
                ["arm-none-eabi-gcc", f"-mcpu={mcpu}", "-mthumb", "-I", str(root / "arch"),
                 "-E", "-P", "-x", "c", "-"], input='#include "fx_arch.h"\nFX_HAVE_DSP\n',
                capture_output=True, text=True)
            if r.returncode != 0:
                # Older GCC lacks the newer cores and some +nodsp forms.
                if mcpu in ("cortex-m0", "cortex-m3", "cortex-m4", "cortex-m33"):
                    wrong.append(f"{mcpu} (refused by GCC)")
                continue
            if fnn_tflite.rows_for(mcpu) != (r.stdout.split()[-1] == "1"):
                wrong.append(mcpu)
    return wrong


class Add(ctypes.Structure):
    _fields_ = [("z1", ctypes.c_int32), ("z2", ctypes.c_int32), ("m", ctypes.c_int32 * 3),
                ("sh", ctypes.c_int8 * 3), ("o", Out)]


class Net:
    """Builds a model layer by layer with random int8 weights, each output at
    a scale that spreads its sums over most of int8."""

    def __init__(self, shape, rng):
        self.m, self.rng = tfl.Model(), rng
        self.x = self.cur = self.t(shape, 0.05, int(rng.integers(-128, 128)))

    def t(self, shape, scale, zp, **kw):
        return self.m.tensor(f"t{len(self.m.tensors)}", shape, tfl.INT8, scale=scale,
                             zp=zp, **kw)

    def info(self, t):
        name, shape, _, scales, zps, _, _ = self.m.tensors[t]
        return shape, scales[0], zps[0]

    def out(self, scale, act):
        return -128 if act in (RELU, RELU6) else int(self.rng.integers(-100, 100))

    def window(self, h, w, kh, kw, sh, sw, same):
        if same:
            return -(-h // sh), -(-w // sw)
        return (h - kh) // sh + 1, (w - kw) // sw + 1

    def conv(self, oc, kh, kw, s=(1, 1), same=True, act=RELU, src=None, dw=0, lim=127):
        src = self.cur if src is None else src
        (_, h, w, c), sx, zx = self.info(src)
        oh, ow = self.window(h, w, kh, kw, s[0], s[1], same)
        oc = c * dw if dw else oc
        s_w = (self.rng.uniform(0.5, 1.5, oc) * 0.004 * (127 / lim)).astype(np.float32)
        k = kh * kw * (1 if dw else c)
        s_y = float(sx * float(np.mean(s_w)) * lim * math.sqrt(k) / 3.0)
        shape = [1, kh, kw, oc] if dw else [oc, kh, kw, c]
        wt = self.m.tensor(f"w{len(self.m.tensors)}", shape, tfl.INT8, scale=list(s_w),
                           zp=[0] * oc, axis=3 if dw else 0,
                           data=self.rng.integers(-lim, lim + 1, shape, dtype=np.int8))
        bscale = [float(np.float32(sx) * v) for v in s_w]
        b = self.m.tensor(f"b{len(self.m.tensors)}", [oc], tfl.INT32, scale=bscale,
                          zp=[0] * oc, data=self.rng.integers(-2000, 2000, oc, dtype=np.int32))
        y = self.t([1, oh, ow, oc], s_y, self.out(s_y, act))
        opts = dict(Padding=0 if same else 1, StrideH=s[0], StrideW=s[1],
                    FusedActivationFunction=act)
        if dw:
            self.m.op("DEPTHWISE_CONV_2D", [src, wt, b], [y], DepthMultiplier=dw, **opts)
        else:
            self.m.op("CONV_2D", [src, wt, b], [y], **opts)
        self.cur = y
        return y

    def pool(self, op, kh, kw, s, same=False, act=0):
        (_, h, w, c), sx, zx = self.info(self.cur)
        oh, ow = self.window(h, w, kh, kw, s[0], s[1], same)
        y = self.t([1, oh, ow, c], sx, zx)
        self.m.op(op, [self.cur], [y], Padding=0 if same else 1, StrideH=s[0],
                  StrideW=s[1], FilterHeight=kh, FilterWidth=kw,
                  FusedActivationFunction=act)
        self.cur = y
        return y

    def pad(self, top, bottom, left, right):
        (_, h, w, c), sx, zx = self.info(self.cur)
        p = self.m.tensor(f"p{len(self.m.tensors)}", [4, 2], tfl.INT32,
                          data=[[0, 0], [top, bottom], [left, right], [0, 0]])
        y = self.t([1, h + top + bottom, w + left + right, c], sx, zx)
        self.m.op("PAD", [self.cur, p], [y])
        self.cur = y
        return y

    def mean(self, rescale, keep):
        (_, h, w, c), sx, zx = self.info(self.cur)
        axes = self.m.tensor(f"a{len(self.m.tensors)}", [2], tfl.INT32, data=[1, 2])
        y = self.t([1, 1, 1, c] if keep else [1, c], sx * rescale,
                   int(self.rng.integers(-100, 100)))
        self.m.op("MEAN", [self.cur, axes], [y], KeepDims=keep)
        self.cur = y
        return y

    def reshape(self, shape):
        _, sx, zx = self.info(self.cur)
        st = self.m.tensor(f"s{len(self.m.tensors)}", [len(shape)], tfl.INT32, data=shape)
        y = self.t(shape, sx, zx)
        self.m.op("RESHAPE", [self.cur, st], [y])
        self.cur = y
        return y

    def fc(self, n_out, act=0):
        shape, sx, zx = self.info(self.cur)
        n_in = int(np.prod(shape))
        s_w = float(self.rng.uniform(0.002, 0.01))
        wt = self.m.tensor(f"w{len(self.m.tensors)}", [n_out, n_in], tfl.INT8, scale=s_w,
                           zp=0, data=self.rng.integers(-127, 128, (n_out, n_in),
                                                        dtype=np.int8))
        b = self.m.tensor(f"b{len(self.m.tensors)}", [n_out], tfl.INT32,
                          scale=float(np.float32(sx) * np.float32(s_w)), zp=0,
                          data=self.rng.integers(-2000, 2000, n_out, dtype=np.int32))
        s_y = sx * s_w * 127.0 * math.sqrt(n_in) / 3.0
        y = self.t([1, n_out], s_y, self.out(s_y, act))
        self.m.op("FULLY_CONNECTED", [self.cur, wt, b], [y], FusedActivationFunction=act)
        self.cur = y
        return y

    def softmax(self):
        shape, _, _ = self.info(self.cur)
        y = self.t(shape, 1.0 / 256.0, -128)
        self.m.op("SOFTMAX", [self.cur], [y], Beta=1.0)
        self.cur = y
        return y

    def table(self, op, scale, zp, src=None, **opts):
        src = self.cur if src is None else src
        shape, _, _ = self.info(src)
        y = self.t(shape, scale, zp)
        self.m.op(op, [src], [y], **opts)
        self.cur = y
        return y

    def add(self, a, b, act=0):
        shape, sa, _ = self.info(a)
        _, sb, _ = self.info(b)
        s_y = (sa + sb) * 0.7
        y = self.t(shape, s_y, self.out(s_y, act))
        self.m.op("ADD", [a, b], [y], FusedActivationFunction=act)
        self.cur = y
        return y

    def concat(self, ts, axis):
        shapes = [self.info(t)[0] for t in ts]
        _, sx, zx = self.info(ts[0])
        shape = list(shapes[0])
        shape[axis] = sum(s[axis] for s in shapes)
        y = self.t(shape, sx, zx)
        self.m.op("CONCATENATION", ts, [y], Axis=axis)
        self.cur = y
        return y

    def build(self):
        return self.m.build(inputs=[self.x], outputs=[self.cur])


def net_r2(rng):
    n = Net([1, 1, 128, 3], rng)
    n.conv(16, 1, 5, same=False)
    n.pool("MAX_POOL_2D", 1, 2, (1, 2))
    n.conv(32, 1, 5, same=False)
    n.pool("MAX_POOL_2D", 1, 2, (1, 2))
    n.conv(32, 1, 3, same=False)
    n.mean(1.0, False)
    n.fc(8)
    return n.build()


def net_r5(rng):
    n = Net([1, 28, 28, 1], rng)
    n.conv(8, 3, 3)
    n.pool("MAX_POOL_2D", 2, 2, (2, 2))
    n.conv(16, 3, 3)
    n.pool("MAX_POOL_2D", 2, 2, (2, 2))
    n.reshape([1, 7 * 7 * 16])
    n.fc(10)
    n.softmax()
    return n.build()


def net_r3(rng, lim=127):
    n = Net([1, 49, 10, 1], rng)
    n.conv(64, 10, 4, s=(2, 2), lim=lim)
    for _ in range(4):
        n.conv(0, 3, 3, dw=1)
        n.conv(64, 1, 1, lim=lim)
    n.mean(1.0, False)
    n.fc(12)
    n.softmax()
    return n.build()


def net_mixed(rng):
    """Every converted operator at least once, around a residual add and a
    concatenation."""
    n = Net([1, 8, 8, 4], rng)
    n.pad(2, 0, 0, 2)
    a = n.conv(8, 3, 3, same=False, act=RELU6)
    b = n.conv(0, 3, 3, dw=1, act=0)
    c = n.add(a, b)
    _, sa, za = n.info(a)
    n.table("HARD_SWISH", 0.04, -20)
    d = n.table("LEAKY_RELU", sa, za, Alpha=0.2)
    n.concat([d, a], 3)
    n.pool("AVERAGE_POOL_2D", 2, 2, (2, 2), same=True)
    n.conv(0, 3, 3, s=(2, 2), dw=2, act=RELU)
    n.table("LOGISTIC", 1.0 / 256.0, -128)
    n.table("TANH", 1.0 / 128.0, 0)
    n.mean(0.7, True)
    n.reshape([1, 32])
    n.fc(4)
    n.softmax()
    return n.build(), c


def net_rows(rng):
    """Joins at the busiest point, and layers that must not run in place."""
    n = Net([1, 4, 4, 2], rng)
    n.conv(4, 3, 3)
    n.pool("MAX_POOL_2D", 3, 3, (1, 1), same=True)
    x = n.conv(16, 1, 1)
    g1 = n.pool("MAX_POOL_2D", 4, 4, (1, 1))
    n.cur = x
    g2 = n.pool("AVERAGE_POOL_2D", 4, 4, (1, 1))
    n.concat([g2, g1], 3)
    m = n.reshape([1, 32])
    heads = []
    for k in (96, 80, 64):
        n.cur = m
        n.fc(k)
        heads.append(n.table("TANH", 1.0 / 128.0, 0))
    ab = n.concat(heads[:2], 1)
    t = n.table("LOGISTIC", 1.0 / 256.0, -128, src=heads[0])
    n.concat([ab, heads[2]], 1)
    n.fc(64)
    u = n.table("TANH", 1.0 / 128.0, 0)
    n.cur = t
    v = n.fc(64)
    n.add(n.add(u, v), heads[2])
    n.fc(3)
    return n.build()


def net_random(rng):
    n = Net([1, int(rng.integers(3, 9)), int(rng.integers(3, 9)),
             int(rng.choice([1, 3, 4, 8]))], rng)
    maps = [n.x]
    for _ in range(int(rng.integers(2, 7))):
        src = maps[int(rng.integers(len(maps)))]
        (_, h, w, c), _, _ = n.info(src)
        r = int(rng.integers(6))
        n.cur = src
        if r == 0:
            s = int(rng.integers(1, 3))
            y = n.conv(int(rng.choice([4, 8])), 3, 3, s=(s, s), act=int(rng.choice([0, RELU])))
        elif r == 1:
            y = n.conv(0, 3, 3, dw=1)
        elif r == 2 and min(h, w) >= 3:
            k, s = int(rng.integers(2, 4)), int(rng.integers(1, 3))
            y = n.pool(str(rng.choice(["MAX_POOL_2D", "AVERAGE_POOL_2D"])), k, k, (s, s),
                       same=bool(rng.integers(2)))
        elif r == 5:
            d = n.conv(0, 3, 3, dw=int(rng.integers(1, 3)))
            if rng.integers(2):
                maps.append(d)
            y = n.conv(int(rng.choice([c, 2 * c, max(c // 2, 1)])), 1, 1)
        elif r == 3:
            op = str(rng.choice(["TANH", "LOGISTIC", "HARD_SWISH"]))
            scale, zp = {"TANH": (1.0 / 128.0, 0),
                         "LOGISTIC": (1.0 / 256.0, -128)}.get(op, (0.04, -10))
            y = n.table(op, scale, zp)
        else:
            same = [t for t in maps if n.info(t)[0] == n.info(src)[0]]
            y = n.add(src, same[int(rng.integers(len(same)))])
        maps.append(y)
    n.cur = maps[int(rng.integers(1, len(maps)))]
    m = n.mean(1.0, False)
    heads = []
    for _ in range(int(rng.integers(1, 4))):
        n.cur = m
        n.fc(int(rng.integers(2, 9)))
        heads.append(n.table("TANH", 1.0 / 128.0, 0))
    if len(heads) > 1:
        n.concat(heads, 1)
    n.fc(int(rng.integers(2, 6)))
    return n.build()


def case_plans(out_dir, count=300, checked=10, seed=500):
    """Random graphs converted, the first few run against the interpreter."""
    bad, shared, fused = 0, 0, 0
    for k in range(count):
        path = Path(out_dir) / f"plan{k}.tflite"
        path.write_bytes(net_random(np.random.default_rng(seed + k)))
        try:
            cname, report = fnn_tflite.convert(path, out_dir, tflite_tables=True)
        except fnn_tflite.ConvertError as e:
            print(f"  plan{k}: {e}")
            bad += 1
            continue
        shared += "in place" in report or "no copy" in report
        fused += " dwpw " in report or " convpool " in report
        if k < checked:
            bad += fnn_tflite.check(path, out_dir, cname, "tflite", runs=20, seed=k)[1]
    return count, shared, fused, bad


def block(mult=1, s=(1, 1), k=1, oc=8, pad=False, same=True, branch=False, tail=0,
          h=6, last=False, lim=127):
    """A depthwise 3 x 3 layer and the convolution after it, on an h x 5 x 8 map."""
    def make(rng):
        n = Net([1, h, 5, 8], rng)
        n.conv(8, 1, 1)
        if pad:
            n.pad(1, 1, 1, 1)
        d = n.conv(0, min(h, 3), 3, s=s, same=same and not pad, dw=mult)
        y = n.conv(oc, k, k, lim=lim)
        if last:
            n.cur = d
            return n.build()
        if branch:
            n.add(y, d)
        if tail:
            n.conv(tail, 3, 3)
        n.mean(1.0, False)
        return n.build()
    return make


# Whether each block can fuse, whether it does, and whether it then runs in place.
BLOCKS = (("1 x 1 to 8 channels", block(), True, True, True),
          ("1 x 1 to 16, which only grows the arena", block(oc=16), True, False, False),
          ("2 outputs per channel, 1 x 1 to 12, not in place", block(mult=2, oc=12),
           True, True, False),
          ("2 outputs per channel, 1 x 1 to 8", block(mult=2), True, True, True),
          ("padding from a PAD before it", block(pad=True), True, True, True),
          ("depthwise of stride 2", block(s=(2, 2)), False, False, False),
          ("one row, depthwise of stride 2 down it", block(s=(2, 1), h=1), False, False,
           False),
          ("depthwise without padding, which shrinks the map", block(same=False),
           False, False, False),
          ("the depthwise output is the model's output", block(last=True), False, False,
           False),
          ("3 x 3 after the depthwise", block(k=3), False, False, False),
          ("the depthwise output read again", block(branch=True), False, False, False),
          ("a larger layer after it, which sets the arena", block(tail=64), True, False,
           False),
          ("int4 1 x 1", block(lim=7), True, True, True),
          ("ternary 1 x 1 to 12, 2 outputs per channel", block(mult=2, oc=12, lim=1),
           True, True, False))


def conv_pool(op="MAX_POOL_2D", k=2, s=2, same=False, again=False, last=False, tail=0,
              dw=False, reshape=False, lim=127):
    """A 3 x 3 convolution to 16 channels and a pool after it, on a 12 x 12 x 4 map."""
    def make(rng):
        n = Net([1, 12, 12, 4], rng)
        if dw:
            n.conv(0, 3, 3, dw=1)
            y = n.conv(16, 1, 1)
        else:
            y = n.conv(16, 3, 3, lim=lim)
        if reshape:
            n.reshape([1, 6, 24, 16])
        n.pool(op, k, k, (s, s), same=same)
        if again:
            n.cur = y
        if last:
            n.cur = y
            return n.build()
        if tail:
            n.conv(tail, 3, 3)
        n.mean(1.0, False)
        return n.build()
    return make


POOLS = (("a 2 x 2 max pool", conv_pool(), True, True, False),
         ("a 3 x 3 max pool of stride 1, SAME", conv_pool(k=3, s=1, same=True), True, True,
          False),
         ("an average pool", conv_pool("AVERAGE_POOL_2D"), False, False, False),
         ("the convolution's output read again", conv_pool(again=True), False, False,
          False),
         ("the convolution's output is the model's output", conv_pool(last=True), False,
          False, False),
         ("a larger layer after it, which sets the arena", conv_pool(tail=128), True,
          False, False),
         ("a RESHAPE between them", conv_pool(reshape=True), False, False, False),
         ("a depthwise layer and 1 x 1 before the pool", conv_pool(dw=True), True, True,
          False),
         ("int4 weights", conv_pool(lim=7), False, False, False))


def case_fused(name, make, can, fused, in_place, out_dir, seed):
    """A block converted, its fusion as wanted, and run against the interpreter."""
    path = Path(out_dir) / f"block{seed}.tflite"
    path.write_bytes(make(np.random.default_rng(seed)))
    cname, report = fnn_tflite.convert(path, out_dir)
    row = [r for r in report.splitlines() if " dwpw " in r or " convpool " in r]
    wrong = (bool(re.search(r"of 1 layer pairs", report)) != can or bool(row) != fused or
             bool(row and ", in place" in row[0]) != in_place)
    bad = [fnn_tflite.check(path, out_dir, cname, mode, runs=50, seed=seed)[1]
           for mode in ("up", "away", "gemmlowp", "tflite")]
    tensors, _, _, outputs = fnn_tflite.load(path)
    kind = "block" if seed < 160 else "conv and pool"
    return f"{kind}, {name}", 50 * tensors[outputs[0]].size(), bad, wrong


ARENAS = {"r2": 2928, "r5": 2872, "r3": 9280, "r3_s4": 9672, "r3_s2": 9672,
          "rows": 400, "mixed": 2048,
          "cnn_keras": 1280, "mlp_keras": 48}


def case_arenas(out_dir):
    """Each named model's arena, live bound and wanted arena."""
    rows = []
    made = [("r2", net_r2), ("r5", net_r5), ("r3", net_r3),
            ("r3_s4", lambda rng: net_r3(rng, 7)), ("r3_s2", lambda rng: net_r3(rng, 1)),
            ("rows", net_rows), ("mixed", net_mixed)]
    paths = []
    for name, make in made:
        blob = make(np.random.default_rng(7))
        path = Path(out_dir) / f"{name}.tflite"
        path.write_bytes(blob[0] if isinstance(blob, tuple) else blob)
        paths.append((name, path))
    paths += [(p.stem, p) for p in sorted((Path(__file__).parent / "models").glob("*.tflite"))]
    for name, path in paths:
        report = fnn_tflite.convert(path, out_dir)[1]
        arena, bound = map(int, re.search(r"Arena (\d+) B, with (\d+) B", report).groups())
        rows.append((name, arena, bound, ARENAS[name]))
    return rows


NETS = (("R2, IMU gesture: conv1d x 3, pools, mean, dense", net_r2, 300),
        ("R5, 28 x 28 CNN: conv, pool x 2, dense, softmax", net_r5, 200),
        ("R3, keyword spotting DS-CNN, 4 depthwise blocks", net_r3, 50),
        ("R3 with int4 convolutions", lambda rng: net_r3(rng, 7), 50),
        ("R3 with ternary convolutions", lambda rng: net_r3(rng, 1), 50),
        ("joins along a row, and layers that must not run in place", net_rows, 300))


def case_net(name, make, runs, out_dir, seed, tflite_tables=False):
    """A model built by Net, converted, and run against the interpreter in
    every rounding mode."""
    blob = make(np.random.default_rng(seed))
    blob = blob[0] if isinstance(blob, tuple) else blob
    path = Path(out_dir) / f"net{seed}.tflite"
    path.write_bytes(blob)
    cname, report = fnn_tflite.convert(path, out_dir, tflite_tables=tflite_tables)
    bad = [fnn_tflite.check(path, out_dir, cname, mode, runs=runs, seed=seed)[1]
           for mode in ("up", "away", "gemmlowp", "tflite")]
    n = runs * int(np.prod(fnn_tflite.load(path)[0][fnn_tflite.load(path)[3][0]].shape))
    return name, n, bad


PACKED_LAYER = re.compile(r"FNN_(?:Dense|Conv) l\d+ = \{[^;]*?\.packed = 1u")


def case_rows(name, make, runs, out_dir, seed, stream=False):
    path = Path(out_dir) / f"rows{seed}.tflite"
    path.write_bytes(make(np.random.default_rng(seed)))
    cname = fnn_tflite.convert(path, out_dir, name=f"packed{seed}")[0]
    packed = len(PACKED_LAYER.findall((Path(out_dir) / f"{cname}.c").read_text()))
    cname = fnn_tflite.convert(path, out_dir, name=f"rows{seed}", stream=stream,
                               rows=True)[0]
    bad = [fnn_tflite.check(path, out_dir, cname, "tflite", runs=runs, seed=seed,
                            defines=d)[1] for d in ((), ("-DFX_EMULATE_DSP",))]
    if stream:
        bad.append(fnn_tflite.check_stream(out_dir, cname, "tflite", windows=40,
                                           seed=seed)[1])
    n = runs * int(np.prod(fnn_tflite.load(path)[0][fnn_tflite.load(path)[3][0]].shape))
    left = len(PACKED_LAYER.findall((Path(out_dir) / f"{cname}.c").read_text()))
    return name, n, bad, packed == 0 or left != 0


ROWS = (("R2, weights in rows, streamed too", net_r2, 100, True),
        ("R5, weights in rows", net_r5, 100, False),
        ("R3, weights in rows", net_r3, 20, False),
        ("joins along a row, weights in rows", net_rows, 100, False))


# Scales where a multiplier from the float32 product rounds some sums apart.
def net_stream(rng):
    """A random causal 1-D model narrowed to one column, then a random head."""
    n = Net([1, 1, int(rng.integers(16, 97)), int(rng.choice([1, 2, 3, 6]))], rng)
    for _ in range(int(rng.integers(1, 5))):
        w = n.info(n.cur)[0][2]
        s = int(rng.integers(1, 4))
        ks = [k for k in range(1, min(w, 7) + 1) if (w - k) % s == 0 and (w - k) // s >= 1]
        if not ks:
            break
        k, r = int(rng.choice(ks)), int(rng.integers(4))
        if r < 2:
            n.conv(int(rng.choice([4, 8, 12])), 1, k, s=(1, s), same=False,
                   act=int(rng.choice([0, RELU])))
        elif r == 2:
            n.conv(0, 1, k, s=(1, s), same=False, dw=int(rng.integers(1, 3)))
        else:
            n.pool(str(rng.choice(["MAX_POOL_2D", "AVERAGE_POOL_2D"])), 1, k, (1, s))
    w = n.info(n.cur)[0][2]
    end = int(rng.integers(3))
    if end == 0:
        n.mean(1.0, True)
    elif end == 1:
        n.conv(8, 1, w, same=False)
    else:
        n.pool("MAX_POOL_2D", 1, w, (1, 1))
    tail = int(rng.integers(4))
    if tail == 1:
        n.conv(8, 1, 3)
    n.reshape([1, n.info(n.cur)[0][3]])
    if tail == 2:
        m, heads = n.cur, []
        for _ in range(2):
            n.cur = m
            n.fc(int(rng.integers(2, 9)))
            heads.append(n.table("TANH", 1.0 / 128.0, 0))
        n.concat(heads, 1)
    if tail != 3:
        n.fc(int(rng.integers(2, 9)))
        if rng.integers(2):
            n.softmax()
    return n.build()


def net_stream_keras(rng):
    """Conv1D and MaxPool1D as Keras exports them."""
    n = Net([1, 64, 3], rng)
    n.reshape([1, 1, 64, 3])
    n.conv(8, 1, 5, same=False)
    n.reshape([1, 60, 8])
    n.reshape([1, 1, 60, 8])
    n.pool("MAX_POOL_2D", 1, 2, (1, 2))
    n.reshape([1, 30, 8])
    n.reshape([1, 1, 30, 8])
    n.conv(8, 1, 3, s=(1, 3), same=False)
    n.mean(1.0, False)
    n.fc(4)
    return n.build()


def case_stream(name, make, out_dir, seed, modes=("up", "away", "gemmlowp", "tflite"),
                interpreter=True):
    """A streamed model against its batch run and the interpreter."""
    path = Path(out_dir) / f"stream{seed}.tflite"
    path.write_bytes(make(np.random.default_rng(seed)))
    cname, report = fnn_tflite.convert(path, out_dir, stream=True)
    bad = 0
    if interpreter:
        bad = fnn_tflite.check(path, out_dir, cname, "tflite", runs=50, seed=seed)[1]
    total = [0] * len(MODES)
    for m in modes:
        k, more = fnn_tflite.check_stream(out_dir, cname, m, windows=40, seed=seed)
        total[MODES.index("FNN_ROUND_" + m.upper())] = more
    return name, k, total, bad, report


STREAMS = (("R2, IMU gesture", net_r2), ("Conv1D and MaxPool1D as Keras writes them",
                                         net_stream_keras))


def case_cxx(out_dir):
    """The classes of --cxx against the generated C, run and step."""
    out = Path(out_dir) / "cxx"
    out.mkdir(parents=True, exist_ok=True)
    path = out / "cxxr2.tflite"
    path.write_bytes(net_r2(np.random.default_rng(190)))
    fnn_tflite.convert(path, out, name="cxxr2", stream=True, cxx=True,
                       namespace="app::models")
    root = Path(__file__).resolve().parents[2]
    inc = [f"-I{root / d}" for d in ("arch", "nn/include", "math/include", "utils/include")]
    warn = ["-Wall", "-Wextra", "-Wshadow", "-Wconversion", "-Wsign-conversion", "-Werror"]
    srcs = [out / "cxxr2.c"] + [p for d in ("nn", "math", "utils")
                                for p in sorted((root / d / "src").glob("*.c"))]
    objs = []
    for s in srcs:
        o = out / (s.stem + ".o")
        subprocess.run(["cc", "-std=c11", "-O2", *warn, *inc, "-c", str(s), "-o", str(o)],
                       check=True)
        objs.append(str(o))
    exe = out / "cxx_model"
    subprocess.run(["c++", "-std=c++17", "-O2", "-Wpedantic", *warn, *inc, f"-I{out}",
                    str(Path(__file__).with_name("cxx_model.cpp")), *objs, "-lm",
                    "-o", str(exe)], check=True)
    n, bad = map(int, subprocess.run([str(exe)], capture_output=True, text=True,
                                     check=True).stdout.split())
    return n, bad


def case_stream_errors(out_dir):
    """Models the converter must refuse to stream, and the words of each refusal."""
    rng = np.random.default_rng(6)
    cases = []
    n = Net([1, 1, 32, 3], rng)
    n.conv(8, 1, 5, same=True)
    n.mean(1.0, False)
    cases.append(("SAME padding", n.build(), "VALID"))
    n = Net([1, 4, 32, 3], rng)
    n.conv(8, 1, 5, same=False)
    n.mean(1.0, False)
    cases.append(("four rows", n.build(), "one row"))
    n = Net([1, 1, 32, 3], rng)
    n.conv(8, 1, 3, s=(1, 2), same=False)
    n.mean(1.0, False)
    cases.append(("a trailing column", n.build(), "cover the input exactly"))
    n = Net([1, 1, 32, 4], rng)
    a = n.conv(4, 1, 1, same=False)
    n.add(a, n.x)
    n.mean(1.0, False)
    cases.append(("a residual add", n.build(), "is read by 2 operators"))
    n = Net([1, 1, 32, 4], rng)
    n.conv(4, 1, 1, same=False)
    n.table("TANH", 1.0 / 128.0, 0)
    n.mean(1.0, False)
    cases.append(("a table", n.build(), "only convolutions, pools and MEAN"))
    n = Net([1, 1, 32, 4], rng)
    n.conv(4, 1, 3, same=False)
    cases.append(("a wide output", n.build(), "before the model's output"))
    n = Net([1, 1, 32, 3], rng)
    n.conv(8, 1, 5, same=False, lim=7)
    n.mean(1.0, False)
    cases.append(("int4 weights", n.build(), "sub-byte"))
    wrong = []
    for name, blob, words in cases:
        path = Path(out_dir) / "refused.tflite"
        path.write_bytes(blob)
        try:
            fnn_tflite.convert(path, out_dir, stream=True)
            wrong.append(f"{name}: converted")
        except fnn_tflite.ConvertError as e:
            if words not in str(e):
                wrong.append(f"{name}: {e}")
    return len(cases), wrong


FC_TIE_SCALES = ((0.0281082876, 0.00989397056, 0.0380361415),
                 (0.080838725, 0.00272454624, 0.0402170271),
                 (0.0974520966, 0.00797197688, 0.0396611318))


def case_fc_ties(s_in, s_w, s_out, out_dir):
    """One input and 128 outputs of weight 1, their biases 256 apart, which
    lets the 256 inputs reach every sum from -16384 to 16383."""
    m = tfl.Model()
    x = m.tensor("x", [1, 1], tfl.INT8, scale=s_in, zp=0)
    w = m.tensor("w", [128, 1], tfl.INT8, scale=s_w, zp=0, data=np.ones((128, 1)))
    b = m.tensor("b", [128], tfl.INT32, scale=float(np.float32(s_in) * np.float32(s_w)),
                 zp=0, data=np.arange(-16384 + 128, 16384, 256, dtype=np.int32))
    y = m.tensor("y", [1, 128], tfl.INT8, scale=s_out, zp=0)
    m.op("FULLY_CONNECTED", [x, w, b], [y])
    path = Path(out_dir) / f"fcties{int(s_out * 1e6)}.tflite"
    path.write_bytes(m.build())
    cname, _ = fnn_tflite.convert(path, out_dir)
    feeds = [np.array([[v]], np.int8) for v in range(-128, 128)]
    bad = [fnn_tflite.check(path, out_dir, cname, mode, feeds=feeds)[1]
           for mode in ("up", "away", "gemmlowp", "tflite")]
    return f"fully connected, sums -16384 .. 16383, out scale {s_out:.6g}", 256 * 128, bad


def case_convert_errors(out_dir):
    """Models the converter must refuse, and the words its message must hold."""
    cases = []
    m = tfl.Model()
    x = m.tensor("x", [2, 3], tfl.INT8, scale=0.1, zp=0)
    perm = m.tensor("perm", [2], tfl.INT32, data=[1, 0])
    y = m.tensor("y", [3, 2], tfl.INT8, scale=0.1, zp=0)
    m.op("TRANSPOSE", [x, perm], [y])
    cases.append(("transpose", m.build(inputs=[x], outputs=[y]),
                  "op 0 (TRANSPOSE) is not supported"))
    m = tfl.Model()
    x = m.tensor("x", [1, 4], tfl.FLOAT32)
    y = m.tensor("y", [1, 4], tfl.INT8, scale=0.1, zp=0)
    m.op("QUANTIZE", [x], [y])
    cases.append(("float input", m.build(inputs=[x], outputs=[y]),
                  "input 'x' is FLOAT32"))
    m = tfl.Model()
    x = m.tensor("x", [1, 4], tfl.INT8, scale=0.1, zp=0)
    y = m.tensor("y", [1, 4], tfl.INT8, scale=0.1, zp=0)
    m.op("SOFTMAX", [x], [y], Beta=1.0)
    cases.append(("softmax output scale", m.build(inputs=[x], outputs=[y]),
                  "scale of 1/256"))
    rng = np.random.default_rng(5)
    n = Net([1, 4, 4, 8], rng)
    a = n.cur
    b = n.t([1, 1, 1, 8], 0.05, 0, data=[1] * 8)
    y = n.t([1, 4, 4, 8], 0.07, 0)
    n.m.op("ADD", [a, b], [y])
    cases.append(("broadcast add", n.m.build(inputs=[a], outputs=[y]), "broadcasting"))
    n = Net([1, 6, 6, 4], rng)
    n.pad(1, 1, 1, 1)
    n.pool("MAX_POOL_2D", 2, 2, (2, 2))
    cases.append(("pad before a pool", n.build(), "PAD that feeds one convolution"))
    n = Net([1, 8, 8, 4], rng)
    n.conv(8, 3, 3)
    n.m.ops[-1][3]["DilationHFactor"] = 2
    cases.append(("dilated conv", n.build(), "dilated"))
    n = Net([1, 4, 4, 8], rng)
    x0 = n.cur
    axes = n.m.tensor("ax", [1], tfl.INT32, data=[3])
    y = n.t([1, 4, 4, 1], 0.05, 0)
    n.m.op("MEAN", [x0, axes], [y], KeepDims=True)
    cases.append(("mean over channels", n.m.build(inputs=[x0], outputs=[y]),
                  "height and width"))
    n = Net([1, 4, 4, 8], rng)
    a = n.conv(8, 1, 1)
    c = n.conv(8, 1, 1, src=n.x)
    n.concat([a, c], 3)
    cases.append(("concat of two scales", n.build(), "must have the scale"))
    n = Net([1, 4], rng)
    n.softmax()
    cases.append(("a library header's name", n.build(), "taken by a flexlib header",
                  "fnn_softmax"))
    cases.append(("text file", b"not a model", "is not a TFLite model"))
    n = Net([1, 4], rng)
    n.m.op("ADD", [n.cur, 99], [n.t([1, 4], 0.05, 0)])
    cases.append(("tensor index", n.build(), "damaged at op 0 (ADD)"))
    m = tfl.Model()
    x = m.tensor("x", [1, 4], tfl.INT8, scale=float("nan"), zp=0)
    y = m.tensor("y", [1, 4], tfl.INT8, scale=0.1, zp=0)
    m.op("TANH", [x], [y])
    cases.append(("scale of NaN", m.build(inputs=[x], outputs=[y]), "damaged at tensor 0"))
    m = tfl.Model()
    x = m.tensor("x", [1, 4], tfl.INT8, scale=0.1, zp=0)
    y = m.tensor("y", [1, 8], tfl.INT8, scale=0.1, zp=0)
    m.op("TANH", [x], [y])
    cases.append(("table of two sizes", m.build(inputs=[x], outputs=[y]), "differ in size"))
    m = tfl.Model()
    x = m.tensor("x", [1, 4], tfl.INT8, scale=0.1, zp=0)
    y = m.tensor("y", [1, 7], tfl.INT8, scale=0.1, zp=0)
    m.op("CONCATENATION", [x, x], [y], Axis=1)
    cases.append(("concat lengths", m.build(inputs=[x], outputs=[y]), "do not add up"))
    m = tfl.Model()
    x = m.tensor("x", [1, 4], tfl.INT8, scale=0.1, zp=0)
    w = m.tensor("w", [2, 4], tfl.INT8, scale=0.1, zp=0, data=[1] * 8)
    b = m.tensor("b", [3], tfl.INT32, scale=0.01, zp=0, data=[1] * 3)
    y = m.tensor("y", [1, 2], tfl.INT8, scale=0.1, zp=0)
    m.op("FULLY_CONNECTED", [x, w, b], [y])
    cases.append(("bias length", m.build(inputs=[x], outputs=[y]), "3 values for 2 outputs"))
    m = tfl.Model()
    x = m.tensor("x", [1, 4], tfl.INT8, scale=0.1, zp=0)
    c = m.tensor("c", [1, 4], tfl.INT8, scale=0.1, zp=0, data=[1] * 4)
    y = m.tensor("y", [1, 4], tfl.INT8, scale=0.1, zp=0)
    m.op("ADD", [x, c], [y])
    cases.append(("constant input", m.build(inputs=[x], outputs=[y]), "'c' is a constant"))
    cases.append(("constant output", m.build(inputs=[x], outputs=[c]), "'c' is a constant"))
    m = tfl.Model()
    x = m.tensor("x", [1, 4], tfl.INT8, scale=0.1, zp=0)
    y = m.tensor("y", [1, 4], tfl.INT8, scale=0.1, zp=0)
    z = m.tensor("z", [1, 4], tfl.INT8, scale=0.1, zp=0)
    m.op("TANH", [x], [y])
    cases.append(("unwritten output", m.build(inputs=[x], outputs=[z]),
                  "damaged at the list of inputs and outputs"))
    wrong = []
    for name, blob, words, *model in cases:
        path = Path(out_dir) / "refused.tflite"
        path.write_bytes(blob)
        try:
            fnn_tflite.convert(path, out_dir, name=model[0] if model else None)
            wrong.append(f"{name}: converted")
        except fnn_tflite.ConvertError as e:
            if words not in str(e):
                wrong.append(f"{name}: {e}")
    return len(cases), wrong


def case_damaged(out_dir, n=1000):
    """Damaged copies of the Keras models. Each must convert or raise ConvertError."""
    rng = np.random.default_rng(12)
    path, wrong = Path(out_dir) / "damaged.tflite", []
    for src in ("cnn_keras", "mlp_keras"):
        good = (Path(__file__).parent / "models" / f"{src}.tflite").read_bytes()
        for i in range(n):
            blob = bytearray(good)
            at = int(rng.integers(len(blob) - 4))
            if i % 4 == 0:
                del blob[at:]
            elif i % 4 == 1:
                for k in rng.integers(len(blob), size=16):
                    blob[k] = rng.integers(256)
            else:
                at &= ~3
                blob[at:at + 4] = (b"\0\0\0\0", b"\xff\xff\xff\xff",
                                   b"\0\0\0\x80", b"\xff\xff\xff\x7f")[i // 4 % 4]
            path.write_bytes(blob)
            try:
                fnn_tflite.convert(path, out_dir, name="damaged")
            except fnn_tflite.ConvertError:
                pass
            except Exception as e:
                wrong.append(f"{src}, copy {i}: {type(e).__name__}: {e}")
    return 2 * n, wrong


def case_layout(out_dir):
    """Models without packed weights, whose C must still check FNN_LAYOUT_VERSION."""
    rng = np.random.default_rng(8)
    want = f"FNN_LAYOUT_VERSION == {fnn_tflite.LAYOUT_VERSION}"
    missing = []
    for name, op in (("softmax", None), ("tanh", "TANH")):
        n = Net([1, 6], rng)
        if op:
            n.table(op, 1.0 / 128.0, 0)
        else:
            n.softmax()
        path = Path(out_dir) / f"layout_{name}.tflite"
        path.write_bytes(n.build())
        cname, _ = fnn_tflite.convert(path, out_dir)
        if want not in (Path(out_dir) / f"{cname}.c").read_text():
            missing.append(name)
    return 2, missing


def case_rounding_link(libdir, out_dir):
    """Links a model and the library in all pairs of modes. Unequal modes must fail."""
    path = Path(out_dir) / "link.tflite"
    path.write_bytes(net_r2(np.random.default_rng(2)))
    fnn_tflite.convert(path, out_dir, name="link", stream=True)
    root = Path(__file__).resolve().parents[2]
    inc = [f"-I{root / d}" for d in ("arch", "nn/include", "math/include", "utils/include")]
    wrong = []
    for a, model in enumerate(MODES):
        for b, library in enumerate(MODES):
            r = subprocess.run(["cc", "-std=c11", "-O2", "-fPIC", "-shared", f"-DFNN_ROUNDING={a}",
                                *inc, str(Path(out_dir) / "link.c"), "-Wl,--no-undefined",
                                str(Path(libdir) / f"libfnn{b}.so"),
                                "-o", str(Path(out_dir) / "liblink.so")],
                               capture_output=True, text=True, env={**os.environ, "LC_ALL": "C"})
            named = f"fnn_built_with_{model[4:].lower()}" in r.stderr
            if (r.returncode == 0) != (a == b) or named != (a != b):
                wrong.append(f"model {model}, library {library}: {r.stderr.strip() or 'linked'}")
    return len(MODES) ** 2, wrong


def case_named(out_dir):
    """The descriptors in the C the converter wrote, each with its fields named."""
    decls = re.findall(r"static const FNN_\w+ \w+ = \{\s*(.)",
                       "".join(p.read_text() for p in Path(out_dir).rglob("*.c")))
    return len(decls), sum(c != "." for c in decls)


def case_table(lib, op, s_in, zx, s_out, zy, f, seed, **options):
    """A one-input operator, as an exact table and as one read back from TFLite."""
    m = tfl.Model()
    x = m.tensor("x", [1, 256], tfl.INT8, scale=s_in, zp=zx)
    y = m.tensor("y", [1, 256], tfl.INT8, scale=s_out, zp=zy)
    m.op(op, [x], [y], **options)
    blob = m.build()
    every = np.arange(-128, 128, dtype=np.int8).reshape(1, 256)
    ref = tfl.run_reference(blob, [every])[0][0]

    exact = np.zeros(256, np.int8)
    assert lib.fnn_lut_s8_build(UNARY(f), s_in, zx, s_out, zy,
                                exact.ctypes.data) == 0
    exact = exact[every[0].view(np.uint8)]
    diff = np.abs(exact.astype(int) - ref.astype(int))

    read = np.zeros(256, np.int8)
    read[every[0].view(np.uint8)] = ref
    rng = np.random.default_rng(seed)
    xs = [rng.integers(-128, 128, (1, 256), dtype=np.int8) for _ in range(20)]
    got = tfl.run_reference(blob, xs)
    out = np.zeros(256, np.int8)
    wrong = 0
    for xv, want in zip(xs, got):
        xc = np.ascontiguousarray(xv[0])
        lib.fnn_lut_s8(xc.ctypes.data, out.ctypes.data, 256, read.ctypes.data)
        wrong += int(np.count_nonzero(out != want[0]))
    name = f"{op.lower()}, scales {s_in:.4g} / {s_out:.4g}, zero points {zx} / {zy}"
    return name, int(np.count_nonzero(diff)), int(diff.max()), 20 * 256, wrong


def case_softmax(libs, n, s_in, zx, beta, seed, runs=200):
    """Softmax of n scores against TFLite's reference softmax, in each mode."""
    m = tfl.Model()
    x = m.tensor("x", [1, n], tfl.INT8, scale=s_in, zp=zx)
    y = m.tensor("y", [1, n], tfl.INT8, scale=1.0 / 256.0, zp=-128)
    m.op("SOFTMAX", [x], [y], Beta=beta)
    rng = np.random.default_rng(seed)
    xs = [rng.integers(-128, 128, (1, n), dtype=np.int8) for _ in range(runs)]
    tab = np.zeros(256, np.uint32)
    out = np.zeros(n, np.int8)
    # plus inputs where the exact softmax and TFLite's arithmetic part
    near = [rng.integers(-128, 128, n, dtype=np.int8) for _ in range(4000)]
    outs = []
    for lib in (libs[AWAY], libs[GEMMLOWP]):
        assert lib.fnn_softmax_s8_build(beta, s_in, tab.ctypes.data) == 0
        outs.append([])
        for xc in near:
            lib.fnn_softmax_s8(xc.ctypes.data, out.ctypes.data, n, tab.ctypes.data)
            outs[-1].append(out.copy())
    xs += [x[None, :] for x, a, g in zip(near, *outs) if (a != g).any()][:runs]
    got = tfl.run_reference(m.build(), xs)
    differ = []
    for lib in libs:
        assert lib.fnn_softmax_s8_build(beta, s_in, tab.ctypes.data) == 0
        d = 0
        for xv, want in zip(xs, got):
            xc = np.ascontiguousarray(xv[0])
            lib.fnn_softmax_s8(xc.ctypes.data, out.ctypes.data, n, tab.ctypes.data)
            d += int(np.count_nonzero(out != want[0]))
        differ.append(d)
    name = f"softmax of {n}, scale {s_in:.4g}, zero point {zx}, beta {beta:g}"
    return name, len(xs) * n, differ


def case_argmax(lib, n, seed, runs=500):
    """ARG_MAX over n values, half the runs full of ties."""
    m = tfl.Model()
    x = m.tensor("x", [1, n], tfl.INT8, scale=0.1, zp=0)
    axis = m.tensor("axis", [1], tfl.INT32, data=[1])
    y = m.tensor("y", [1], tfl.INT32)
    m.op("ARG_MAX", [x, axis], [y])
    rng = np.random.default_rng(seed)
    xs = [rng.integers(-128, 128 if r % 2 else -124, (1, n), dtype=np.int8)
          for r in range(runs)]
    got = tfl.run_reference(m.build(), xs)
    wrong = 0
    for xv, want in zip(xs, got):
        xc = np.ascontiguousarray(xv[0])
        wrong += lib.fnn_argmax_s8(xc.ctypes.data, n) != int(want[0])
    return f"argmax of {n}", runs, wrong


def multiplier(lib, scale):
    mult, rsh = ctypes.c_int32(), ctypes.c_int8()
    assert lib.fnn_quant_from_scale(scale, ctypes.byref(mult), ctypes.byref(rsh)) == 0
    return mult.value, rsh.value


def case_quantize(libs, src, s, zp, seed, n=4096):
    """QUANTIZE from float or int16 (q15) to int8, in each rounding mode. It also
    counts the differences beyond the first 64 floats, which sit next to ties."""
    rng = np.random.default_rng(seed)
    if src == "float":
        xs = (rng.standard_normal(n) * 60.0 * s).astype(np.float32)
        xs[:64] = (np.arange(64, dtype=np.float32) - 32.0) * np.float32(0.5 * s)
        ttype, eff, fn = tfl.FLOAT32, 1.0 / float(np.float32(s)), "fnn_quantize_f32_s8"
        x = None
    else:
        xs = rng.integers(-32768, 32768, n, dtype=np.int16)
        ttype, eff, fn = tfl.INT16, 2.0**-15 / float(np.float32(s)), "fnn_quantize_q15_s8"
    m = tfl.Model()
    if src == "float":
        x = m.tensor("x", [1, n], ttype)
    else:
        x = m.tensor("x", [1, n], ttype, scale=2.0**-15, zp=0)
    y = m.tensor("y", [1, n], tfl.INT8, scale=s, zp=zp)
    m.op("QUANTIZE", [x], [y])
    want = tfl.run_reference(m.build(), [xs.reshape(1, n)])[0][0]
    out = np.zeros(n, np.int8)
    bad, far = [], []
    for lib in libs:
        mult, rsh = multiplier(lib, eff)
        getattr(lib, fn)(xs.ctypes.data, out.ctypes.data, n, mult, rsh, zp)
        bad.append(int(np.count_nonzero(out != want)))
        far.append(int(np.count_nonzero(out[64:] != want[64:])))
    return f"quantize {src} to int8, scale {s:.4g}, zero point {zp}", n, bad, far


def case_dequantize(lib, s, zp):
    """DEQUANTIZE every int8 to float, bit for bit."""
    xs = np.arange(-128, 128, dtype=np.int8)
    m = tfl.Model()
    x = m.tensor("x", [1, 256], tfl.INT8, scale=s, zp=zp)
    y = m.tensor("y", [1, 256], tfl.FLOAT32)
    m.op("DEQUANTIZE", [x], [y])
    want = tfl.run_reference(m.build(), [xs.reshape(1, 256)])[0][0]
    out = np.zeros(256, np.float32)
    lib.fnn_dequantize_s8_f32(xs.ctypes.data, out.ctypes.data, 256,
                              float(np.float32(s)), zp)
    wrong = int(np.count_nonzero(out.view(np.uint32) != want.view(np.uint32)))
    return f"dequantize int8 to float, scale {s:.4g}, zero point {zp}", 256, wrong


def logistic(v):
    return 1.0 / (1.0 + math.exp(-v))


def hard_swish(v):
    return v * min(max(v + 3.0, 0.0), 6.0) / 6.0


def main():
    libs = load(sys.argv[1] if len(sys.argv) > 1 else "build/nn-check")
    cases = [
        (1.0, 1.0, 256.0, 0, 0, 128),           # a scale of 2^-8 makes exact ties
        (1.0, 1.0, 256.0 / 3.0, -3, 5, 37),
        (0.02, 0.5, 0.125, 7, -10, 1000),
        (0.5, 0.5, 0.2, 0, 0, 3),               # 1.25 takes the slower path
        (1e-3, 1e-3, 1e-5, 0, 0, 1),
        (0.1, 0.03, 0.05, -128, -128, 50, RELU),
        (0.1, 0.03, 0.05, 2, 3, 50, RELU6),
        (0.0625, 0.0625, 1.0 / 512.0, -1, 1, 64),  # so does 2, exactly
    ]
    failed = False
    print(f"{'case':58} {'outputs':>8}  " + "  ".join(f"{m[10:]:>8}" for m in MODES))
    for c in cases:
        name, n, bad = case_fc_requant(libs, *c)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= bad[AWAY] != 0 or bad[TFLITE] != 0
    for c in ((256, 64, 0, 1), (64, 12, RELU, 2), (17, 13, RELU6, 3), (1, 70, 0, 4)):
        name, n, bad = case_dense(libs, *c)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= bad[AWAY] != 0 or bad[TFLITE] != 0
    for c in ((5, 5, 64, 64, 1, 1, 1, 0, 0, True, 31),
              (12, 12, 8, 16, 3, 3, 1, 1, RELU, True, 32),
              (1, 68, 16, 32, 1, 5, 1, 0, 0, False, 33),
              (7, 7, 3, 8, 3, 3, 2, 1, RELU6, True, 34),
              (3, 3, 2, 3, 5, 5, 1, 1, 0, False, 35)):
        name, n, bad = case_conv(libs, *c)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= bad[GEMMLOWP] != 0 or bad[TFLITE] != 0
    for c in ((5, 5, 64, 1, 3, 3, 1, 1, 0, True, 41),
              (12, 12, 16, 1, 3, 3, 2, 1, RELU6, True, 42),
              (6, 6, 5, 3, 3, 3, 1, 0, RELU, True, 43),
              (1, 40, 8, 1, 1, 9, 1, 1, 0, False, 44)):
        name, n, bad = case_dwconv(libs, *c)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= bad[GEMMLOWP] != 0 or bad[TFLITE] != 0
    for c in (("MAX_POOL_2D", 16, 16, 16, 2, 2, 2, False, 0, 51),
              ("MAX_POOL_2D", 7, 9, 5, 3, 3, 2, True, RELU, 52),
              ("MAX_POOL_2D", 6, 6, 8, 3, 3, 1, True, RELU6, 53),
              ("AVERAGE_POOL_2D", 5, 5, 64, 5, 5, 1, False, 0, 54),
              ("AVERAGE_POOL_2D", 8, 8, 4, 2, 2, 2, False, 0, 55),
              ("AVERAGE_POOL_2D", 7, 9, 5, 3, 3, 2, True, RELU, 56),
              ("AVERAGE_POOL_2D", 6, 6, 8, 3, 3, 1, True, RELU6, 57),
              ("AVERAGE_POOL_2D", 17, 17, 4, 17, 17, 1, False, 0, 58)):
        name, n, bad = case_pool(libs, *c)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= any(bad)
    for c in ((5, 5, 64, 0.05, 0.05, 61), (7, 7, 16, 0.1, 0.03, 62),
              (2, 2, 16, 0.05, 0.05, 63), (1, 49, 10, 0.02, 0.0625, 64),
              (20, 20, 8, 0.05, 0.05, 65)):
        name, n, bad = case_mean(libs, *c)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= bad[GEMMLOWP] != 0 or bad[TFLITE] != 0
    for c in (([1, 32], 0.05, 0.05, 0.05, 0, 71), ([1, 4, 4, 16], 0.1, 0.03, 0.12, 0, 72),
              ([1, 8, 8, 8], 0.02, 0.5, 0.4, RELU, 73), ([1, 64], 0.25, 0.125, 1.0, 0, 74),
              ([1, 6, 6, 4], 0.07, 0.07, 0.05, RELU6, 75)):
        name, n, bad = case_add(libs, *c)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= bad[GEMMLOWP] != 0 or bad[TFLITE] != 0
    for c in (([[1, 4, 4, 8], [1, 4, 4, 16]], 3, 81),
              ([[1, 2, 5, 3], [1, 2, 5, 1], [1, 2, 5, 6]], 3, 82),
              ([[1, 3, 4, 8], [1, 5, 4, 8]], 1, 83),
              ([[1, 4, 3, 2], [1, 4, 7, 2]], 2, 84)):
        name, n, bad = case_concat(libs, *c)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= any(bad)
    for i, c in enumerate(MODELS):
        name, n, bad = case_model(libs, *c, 90 + i)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= bad[AWAY] != 0 or bad[TFLITE] != 0
        name, n, bad = case_converted(*c, 90 + i, Path(sys.argv[1] if len(sys.argv) > 1
                                                       else "build/nn-check") / "models")
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= bad[AWAY] != 0 or bad[TFLITE] != 0
    models = Path(sys.argv[1] if len(sys.argv) > 1 else "build/nn-check") / "models"
    name, n, bad = case_reshape(models)
    print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
    failed |= bad[AWAY] != 0 or bad[TFLITE] != 0
    for path in sorted((Path(__file__).parent / "models").glob("*.tflite")):
        name, n, bad = case_exported(path, models)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= bad[TFLITE] != 0
    for sc in FC_TIE_SCALES:
        name, n, bad = case_fc_ties(*sc, models)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= bad[AWAY] != 0 or bad[TFLITE] != 0
    for i, (name, make, runs) in enumerate(NETS):
        name, n, bad = case_net(name, make, runs, models, 120 + i)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= bad[TFLITE] != 0
    name, n, bad = case_net("every operator, interpreter tables", net_mixed, 300,
                            models, 130, tflite_tables=True)
    print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
    failed |= bad[TFLITE] != 0
    print(f"\n{'weights in rows, FNN_ROUND_TFLITE':58} {'outputs':>8}  {'plain':>8}  "
          f"{'DSP':>8}  {'stream':>8}")
    for i, (name, make, runs, stream) in enumerate(ROWS):
        name, n, bad, wrong = case_rows(name, make, runs, models, 230 + i, stream)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad) +
              ("  layers left packed" if wrong else ""))
        failed |= any(bad) or wrong
    print(f"\n{'arena for each model, in bytes':58} {'arena':>8}  {'live':>8}  {'wanted':>8}")
    for name, arena, bound, want in case_arenas(models):
        print(f"{name:58} {arena:8}  {bound:8}  {want:8}")
        failed |= arena != want
    print()
    for i, (name, make, can, fused, in_place) in enumerate(BLOCKS):
        name, n, bad, wrong = case_fused(name, make, can, fused, in_place, models, 140 + i)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad) +
              ("  fused wrongly" if wrong else ""))
        failed |= wrong or bad[GEMMLOWP] != 0 or bad[TFLITE] != 0
    for i, (name, make, can, fused, in_place) in enumerate(POOLS):
        name, n, bad, wrong = case_fused(name, make, can, fused, in_place, models, 160 + i)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad) +
              ("  fused wrongly" if wrong else ""))
        failed |= wrong or bad[GEMMLOWP] != 0 or bad[TFLITE] != 0
    print()
    for i, (name, make) in enumerate(STREAMS):
        name, n, bad, batch, _ = case_stream(f"streamed: {name}", make, models, 180 + i)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= any(bad) or batch != 0
    wrong, hops = 0, set()
    for k in range(12):
        _, n, bad, batch, report = case_stream("", net_stream, models, 200 + k,
                                               modes=(("up", "away", "gemmlowp",
                                                       "tflite")[k % 4],),
                                               interpreter=False)
        wrong += sum(bad) + batch
        hops.add(int(re.search(r"an output every (\d+) columns", report).group(1)))
    print(f"{'streamed: random 1-D models, one mode each':58} {12:8}  {wrong:8} wrong"
          f"  (hops {', '.join(map(str, sorted(hops)))})")
    failed |= wrong != 0
    n, bad = case_cxx(models)
    print(f"{'R2 through the --cxx classes, run and step, against the C':58} {n:8}  "
          f"{bad:8} differ")
    failed |= bad != 0
    n, wrong_words = case_stream_errors(models)
    print(f"{'models the converter must refuse to stream':58} {n:8}  "
          f"{len(wrong_words):8} streamed or wrongly worded")
    for w in wrong_words:
        print("  " + w)
    failed |= bool(wrong_words)
    print()
    n, shared, fused, bad = case_plans(models)
    print(f"{'random graphs, plans replayed byte by byte':58} {n:8}  {bad:8} wrong"
          f"  ({shared} share memory, {fused} fuse a pair)")
    failed |= bad != 0
    import bench_models
    stale = bench_models.stale(Path(__file__).resolve().parents[2] / "bench" / "models")
    print(f"{'the bench\'s converted models, converted again':58} "
          f"{2 * len(bench_models.MODELS):8}  {len(stale):8} out of date")
    for f in stale:
        print(f"  bench/models/{f}: run make nn-models")
    failed |= bool(stale)
    n, bad = case_converter_arith(libs[AWAY], libs[GEMMLOWP])
    print(f"{'the converter\'s arithmetic against flexnn\'s':58} {n:8}  {bad:8} differ")
    failed |= bad != 0
    n, wrong = case_convert_errors(models)
    print(f"{'models the converter must refuse':58} {n:8}  {len(wrong):8} converted or wrongly worded")
    for w in wrong:
        print("  " + w)
    failed |= bool(wrong)
    n, wrong = case_damaged(models)
    print(f"{'damaged models':58} {n:8}  {len(wrong):8} raised another exception")
    for w in wrong[:10]:
        print("  " + w)
    failed |= bool(wrong)
    wrong = case_mcpu()
    print(f"{'--mcpu cores against FX_HAVE_DSP from GCC':58} {'':8}  {len(wrong):8} disagree")
    for w in wrong:
        print("  " + w)
    failed |= bool(wrong)
    n, missing = case_layout(models)
    print(f"{'models without packed weights, layout checked':58} {n:8}  {len(missing):8} unchecked")
    failed |= bool(missing)
    n, wrong = case_rounding_link(Path(models).parent, models)
    print(f"{'model and library linked, all pairs of rounding modes':58} {n:8}  "
          f"{len(wrong):8} wrong")
    for w in wrong:
        print("  " + w)
    failed |= bool(wrong)
    n, positional = case_named(Path(models).parent)
    print(f"{'descriptors in the generated C':58} {n:8}  {positional:8} not named")
    failed |= n == 0 or positional != 0
    print("\nmismatches per rounding mode: fully connected layers must match"
          "\nFNN_ROUND_AWAY, as must the models built from them; convolutions, means"
          "\nand adds FNN_ROUND_GEMMLOWP, the interpreter's rules; FNN_ROUND_TFLITE"
          "\nall of them; pools and concatenations every mode\n")

    tables = [
        ("LOGISTIC", 1.0 / 16.0, 0, 1.0 / 256.0, -128, logistic, 5),
        ("LOGISTIC", 0.1, -20, 1.0 / 256.0, -128, logistic, 6),
        ("TANH", 1.0 / 32.0, 0, 1.0 / 128.0, 0, math.tanh, 7),
        ("TANH", 0.05, 10, 1.0 / 128.0, 0, math.tanh, 8),
        ("HARD_SWISH", 0.05, -10, 0.04, -100, hard_swish, 9),
        ("LEAKY_RELU", 0.05, 3, 0.04, -20, lambda v: v if v >= 0 else 0.2 * v, 10),
    ]
    print(f"{'table':58} {'differ':>6} {'by':>3}  {'outputs':>8} {'wrong':>6}")
    for op, *c in tables:
        opts = {"Alpha": 0.2} if op == "LEAKY_RELU" else {}
        name, differ, by, n, wrong = case_table(libs[AWAY], op, *c, **opts)
        print(f"{name:58} {differ:6} {by:3}  {n:8} {wrong:6}")
        failed |= wrong != 0
    print("\nentries of the exact table that differ from TFLite's, and by how much;"
          "\nthe table read from the interpreter must give no wrong outputs")

    print(f"\n{'softmax':58} {'outputs':>8}  " + "  ".join(f"{m[10:]:>8}" for m in MODES))
    for c in ((12, 1.0 / 16.0, 0, 1.0, 11), (10, 0.1, -30, 1.0, 12),
              (12, 0.25, 5, 0.5, 13), (256, 0.05, 0, 1.0, 14),
              (10, 0.35, 0, 1.0, 15), (16, 0.7, 3, 1.0, 16), (12, 3.0, 0, 1.0, 17),
              (64, 0.02, -7, 2.0, 18)):
        name, n, differ = case_softmax(libs, *c)
        print(f"{name:58} {n:8}  " + "  ".join(f"{d:8}" for d in differ))
        failed |= differ[GEMMLOWP] != 0 or differ[TFLITE] != 0
    print("\noutputs that differ from TFLite's softmax: none may in FNN_ROUND_GEMMLOWP"
          "\nor FNN_ROUND_TFLITE, which use its arithmetic. The others round the"
          "\nexact softmax\n")

    print(f"{'case':58} {'outputs':>8}  " + "  ".join(f"{m[10:]:>8}" for m in MODES))
    for c in (("int16", 0.0371, 3, 21), ("int16", 1.0 / 256.0, -128, 22),
              ("float", 0.0371, 3, 23), ("float", 0.5, -10, 24), ("float", 0.003, 0, 25)):
        name, n, bad, far = case_quantize(libs, *c)
        print(f"{name:58} {n:8}  " + "  ".join(f"{b:8}" for b in bad))
        failed |= (bad[GEMMLOWP] != 0 or bad[TFLITE] != 0 if c[0] == "int16"
                   else far[AWAY] != 0 or far[GEMMLOWP] != 0 or far[TFLITE] != 0)
    for s_, zp in ((0.0371, 3), (1.0 / 256.0, -128), (1e-30, 7), (3.0e35, 0)):
        name, n, wrong = case_dequantize(libs[AWAY], s_, zp)
        print(f"{name:58} {n:8}  {wrong:8}")
        failed |= wrong != 0
    print("\nfrom int16, FNN_ROUND_GEMMLOWP must match. From float, FNN_ROUND_AWAY must"
          "\nmatch beyond the 64 values next to ties, where TFLite rounds twice. To float,"
          "\nnothing may differ\n")

    print(f"{'argmax':58} {'runs':>6} {'wrong':>6}")
    for n, seed in ((1, 15), (12, 16), (256, 17)):
        name, runs, wrong = case_argmax(libs[AWAY], n, seed)
        print(f"{name:58} {runs:6} {wrong:6}")
        failed |= wrong != 0
    if failed:
        sys.exit("nn-check: flexnn differs from the TFLite reference kernels")
    print("nn-check: flexnn matches the TFLite reference kernels")


if __name__ == "__main__":
    main()
