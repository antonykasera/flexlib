#!/usr/bin/env python3
# @file gen_pdsc.py
# @brief Write the CMSIS-Pack description of flexlib from the source tree
#
# Copyright (c) 2026 Antony Kasera
# SPDX-License-Identifier: Apache-2.0

import argparse
import re
import sys
import zipfile
from pathlib import Path
from xml.sax.saxutils import escape, quoteattr

ROOT = Path(__file__).resolve().parents[1]
VENDOR, NAME = "AntonyKasera", "flexlib"
PDSC = ROOT / f"{VENDOR}.{NAME}.pdsc"
SCHEMA = "1.7.40"
DESCRIPTION = ("Fixed-point and float math, signal processing and int8 neural-network "
               "inference for Cortex-M, in C11")

# (component, directory, the component it needs, description)
LIBS = [
    ("flexutils", "utils", None,
     "Bit operations, ring buffers, formatting and parsing, CRCs, COBS, random numbers"),
    ("flexmath", "math", "flexutils",
     "Q15, Q31 and Q16.16 arithmetic, float functions, vectors, matrices, quaternions, PID"),
    ("flexdsp", "dsp", "flexmath",
     "Filters, FFTs, windows, correlation, adaptive filters, resampling, speech features"),
    ("flexnn", "nn", "flexmath",
     "int8 neural-network layers with TFLite's arithmetic"),
]

# The internal/ headers go in the component their prefix belongs to (fx_ in flexutils).
PREFIX = {"utils": "fx", "math": "fm", "dsp": "fd", "nn": "fnn"}

# The C++ classes are header-only and versioned with the repository.
CXX = ("cxx", "cxx", "flexdsp",
       "C++17 classes that hold the state and buffers of the C types")


def version():
    text = (ROOT / "arch" / "fx_version.h").read_text()
    parts = [re.search(rf"#define FLEXLIB_VERSION_{p} (\d+)", text).group(1)
             for p in ("MAJOR", "MINOR", "PATCH")]
    return ".".join(parts)


def lib_version(d):
    text = (ROOT / d / "CHANGELOG.md").read_text()
    m = re.search(r"^## (\d+\.\d+\.\d+(?:-[0-9A-Za-z.]+)?) ", text, re.M)
    return m.group(1)


def releases():
    text = (ROOT / "CHANGELOG.md").read_text()
    out = []
    for m in re.finditer(r"^## v(\d+\.\d+\.\d+) \((\d{4}-\d{2}-\d{2})\)\n\n(.+)$", text, re.M):
        out.append((m.group(1), m.group(2), m.group(3).strip()))
    return out


def files(d, with_arch):
    out = [("doc", f"{d}/README.md")]
    if with_arch:
        out.append(("include", "arch/"))
    out.append(("include", f"{d}/include/"))
    heads = (sorted((ROOT / "arch").glob("*.h")) if with_arch else []) + \
        sorted((ROOT / "internal").glob(f"{PREFIX[d]}_*.h")) + \
        sorted((ROOT / d / "include").glob("*.h")) + sorted((ROOT / d / "src").glob("*.h"))
    out += [("header", p.relative_to(ROOT).as_posix()) for p in heads]
    out += [("sourceC", p.relative_to(ROOT).as_posix())
            for p in sorted((ROOT / d / "src").glob("*.c"))]
    return out


def pdsc():
    ver = version()
    rel = releases()
    if not rel or rel[0][0] != ver:
        sys.exit(f"gen_pdsc: fx_version.h is {ver} but the newest release in CHANGELOG.md "
                 f"is {rel[0][0] if rel else 'missing'}")
    url = f"https://github.com/antonykasera/flexlib/releases/download/v{ver}/"
    w = ['<?xml version="1.0" encoding="UTF-8"?>',
         f'<package schemaVersion="{SCHEMA}" '
         'xmlns:xs="http://www.w3.org/2001/XMLSchema-instance" '
         'xs:noNamespaceSchemaLocation="https://raw.githubusercontent.com/Open-CMSIS-Pack/'
         f'Open-CMSIS-Pack-Spec/v{SCHEMA}/schema/PACK.xsd">',
         f"  <vendor>{VENDOR}</vendor>",
         f"  <name>{NAME}</name>",
         f"  <description>{DESCRIPTION}</description>",
         f"  <url>{url}</url>",
         "  <license>LICENSE</license>",
         '  <repository type="git">https://github.com/antonykasera/flexlib.git</repository>',
         "  <releases>"]
    for v, date, text in rel:
        w.append(f'    <release version="{v}" date="{date}">{escape(text)}</release>')
    w += ["  </releases>",
          "  <keywords>"]
    for k in ("fixed-point", "DSP", "FFT", "filters", "neural network", "int8", "Cortex-M"):
        w.append(f"    <keyword>{k}</keyword>")
    w += ["  </keywords>",
          "  <conditions>"]
    for comp in sorted({needs for _, _, needs, _ in LIBS + [CXX] if needs}):
        w += [f'    <condition id="{comp}">',
              f"      <description>Requires the {comp} component</description>",
              f'      <require Cclass="Utility" Cgroup="flexlib" Csub="{comp}"/>',
              "    </condition>"]
    w += ["  </conditions>",
          "  <components>"]
    for comp, d, needs, desc in LIBS:
        cond = f" condition={quoteattr(needs)}" if needs else ""
        w += [f'    <component Cclass="Utility" Cgroup="flexlib" Csub="{comp}" '
              f'Cversion="{lib_version(d)}"{cond}>',
              f"      <description>{escape(desc)}</description>",
              "      <files>"]
        for cat, name in files(d, comp == "flexutils"):
            w.append(f'        <file category="{cat}" name="{name}"/>')
        w += ["      </files>",
              "    </component>"]
    comp, d, needs, desc = CXX
    w += [f'    <component Cclass="Utility" Cgroup="flexlib" Csub="{comp}" '
          f'Cversion="{ver}" condition={quoteattr(needs)}>',
          f"      <description>{escape(desc)}</description>",
          "      <files>",
          f'        <file category="include" name="{d}/include/"/>']
    for p in sorted((ROOT / d / "include").rglob("*.hpp")):
        w.append(f'        <file category="header" name="{p.relative_to(ROOT).as_posix()}"/>')
    w += ["      </files>",
          "    </component>"]
    w += ["  </components>",
          "</package>",
          ""]
    return "\n".join(w)


def pack(text, out):
    """Write the .pack to out, with the pdsc at its root, the files it lists, the
    licence, the README and the API list."""
    names = re.findall(r'<file category="[A-Za-z]+" name="([^"]+)"/>', text)
    names = [n for n in names if not n.endswith("/")]
    names += ["LICENSE", "NOTICE", "README.md", "api/flexlib.api"]
    missing = [n for n in names if not (ROOT / n).is_file()]
    if missing:
        sys.exit(f"gen_pdsc: files listed in the pdsc are missing: {' '.join(missing)}")
    out.mkdir(parents=True, exist_ok=True)
    path = out / f"{VENDOR}.{NAME}.{version()}.pack"
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr(PDSC.name, text)
        for n in sorted(set(names)):
            z.write(ROOT / n, n)
    print(path)


def main():
    ap = argparse.ArgumentParser(description="Write or check the CMSIS-Pack description")
    ap.add_argument("--check", action="store_true",
                    help="fail when the committed pdsc differs from the tree")
    ap.add_argument("--pack", metavar="DIR", type=Path,
                    help="also build <vendor>.<name>.<version>.pack in DIR")
    a = ap.parse_args()
    text = pdsc()
    if a.check or a.pack:
        if not PDSC.exists() or PDSC.read_text() != text:
            sys.exit(f"gen_pdsc: {PDSC.name} is out of date. Run make pdsc.")
        if a.check:
            print(f"{PDSC.name} matches the tree.")
    else:
        PDSC.write_text(text)
    if a.pack:
        pack(text, a.pack)


if __name__ == "__main__":
    main()
