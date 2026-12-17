#!/usr/bin/env python3
"""Writes flexlib's public API as sorted text lines and checks them.

    api_dump.py HEADERS... --out api/flexlib.api       write the baseline
    api_dump.py HEADERS... --check api/flexlib.api     fail if the tree differs from it
    api_dump.py HEADERS... --compat v0.19.0            fail if a 1.x library broke its API

Each line names one entry, such as a C prototype, a macro, an enum value, a type, a
public struct field, a C++ class member, a build-system name or a converter name.
HEADERS are the public C headers. The C++ classes and the enums come from Doxygen's XML.

Copyright (c) 2026 Antony Kasera
SPDX-License-Identifier: Apache-2.0
"""

import argparse
import json
import re
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INCLUDES = ["arch", "utils/include", "math/include", "dsp/include", "nn/include"]
PREFIXES = ("FX_", "FU_", "FM_", "FD_", "FNN_", "FLEXLIB_")


def squash(s):
    """Returns the declaration with the same spacing, whichever tool printed it."""
    s = " ".join(s.split())
    s = re.sub(r"\s*([<>(),=\[\]])\s*", r"\1", s)
    s = re.sub(r"\s*([*&]+)\s*", r" \1", s)
    s = re.sub(r"([*&])(?=[\w{])", r"\1 ", s)
    return s.replace(",", ", ")


def run_cc(cc, headers, *flags):
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(tmp) / "api.h"
        src.write_text("".join(f'#include "{Path(h).name}"\n' for h in headers))
        cmd = [cc, "-mcpu=cortex-m3", "-mthumb", "-std=c11"] + \
              [f"-I{d}" for d in INCLUDES] + list(flags)
        aux = Path(tmp) / "aux.txt"
        if "-aux-info" in flags:
            cmd = [c if c != "AUX" else str(aux) for c in cmd]
            subprocess.run(cmd + ["-fsyntax-only", "-x", "c", str(src)], check=True, cwd=ROOT)
            return aux.read_text()
        return subprocess.run(cmd + ["-x", "c", str(src)], check=True, cwd=ROOT,
                              capture_output=True, text=True).stdout


def functions(cc, headers):
    out = []
    pattern = re.compile(r"/\* ((?:arch|utils|math|dsp|nn)/\S+):\d+:N[CF] \*/ "
                         r"(?:extern |static )?(.*?) (\w+) \((.*?)\);(?: /\* \((.*?)\) .*\*/)?$")
    for line in run_cc(cc, headers, "-aux-info", "AUX").splitlines():
        m = pattern.match(line)
        if not m:
            continue
        ret, name, params, names = m.group(2), m.group(3), m.group(4), m.group(5)
        types = [p.strip() for p in params.split(",")] if params not in ("", "void") else []
        if names:
            types = [re.sub(r"\b" + re.escape(n.strip()) + r"$", "", t).strip()
                     for t, n in zip(types, names.split(","))]
        out.append(f"function {name}({', '.join(squash(t) for t in types)}) -> {squash(ret)}")
    return out


def macros(cc, headers):
    builtin = set(run_cc(cc, [], "-E", "-dM").splitlines())
    out = []
    for line in run_cc(cc, headers, "-E", "-dM").splitlines():
        if line in builtin:
            continue
        m = re.match(r"#define (\w+)(\([^)]*\))?(?: (.*))?$", line)
        if not m or not m.group(1).startswith(PREFIXES):
            continue
        name, args, value = m.group(1), m.group(2) or "", (m.group(3) or "").strip()
        if name.endswith("_H") and not value:
            continue
        if name.startswith("FLEXLIB_VERSION") or args:
            out.append(f"macro {name}{args}")
        else:
            out.append(f"macro {name} = {squash(value)}")
    return out


def text(e):
    return squash("".join(e.itertext())) if e is not None else ""


def doxygen(xml_dir):
    out = []
    for path in sorted(Path(xml_dir).glob("*.xml")):
        if path.name == "index.xml":
            continue
        for cd in ET.parse(path).getroot().iter("compounddef"):
            kind, name = cd.get("kind"), text(cd.find("compoundname"))
            if kind == "file":
                for md in cd.iter("memberdef"):
                    if md.get("kind") == "enum":
                        values = [f"{text(v.find('name'))}{text(v.find('initializer'))}"
                                  for v in md.findall("enumvalue")]
                        out.append(f"enum {text(md.find('name'))} {{{', '.join(values)}}}")
                    elif md.get("kind") == "typedef":
                        out.append(f"typedef {text(md.find('name'))} = {text(md.find('type'))}")
            elif kind == "struct":
                fields = [md for md in cd.iter("memberdef") if md.get("prot") == "public"
                          and md.get("kind") == "variable"]
                if not fields:
                    out.append(f"struct {name} opaque")
                for md in fields:
                    out.append(f"struct {name}.{text(md.find('name'))}: "
                               f"{text(md.find('type'))}{text(md.find('argsstring'))}")
            elif kind == "class":
                tpl = cd.find("templateparamlist")
                params = []
                for p in tpl.findall("param") if tpl is not None else []:
                    params.append(text(p.find("type")) + (" " + text(p.find("declname"))
                                  if p.find("declname") is not None else "") +
                                  ("=" + text(p.find("defval")) if p.find("defval") is not None else ""))
                head = f"class {name}<{', '.join(params)}>" if params else f"class {name}"
                out.append(head)
                for base in cd.findall("basecompoundref"):
                    out.append(f"{head} : {base.get('prot')} {text(base)}")
                for md in cd.iter("memberdef"):
                    if md.get("prot") != "public":
                        continue
                    sig = f"{text(md.find('type'))} {text(md.find('name'))}{text(md.find('argsstring'))}"
                    # Doxygen versions disagree on where they print constexpr.
                    sig = re.sub(r"\bconstexpr\s*", "", squash(sig)).strip()
                    out.append(f"{head} :: {sig}")
    return out


def build_names():
    out = []
    cmake = (ROOT / "CMakeLists.txt").read_text()
    for lib in re.findall(r"^_flexlib_add\((\w+)", cmake, re.M):
        out.append(f"cmake flexlib::{lib}")
    for lib in re.findall(r"add_library\(flexlib::(\w+) ALIAS", cmake):
        out.append(f"cmake flexlib::{lib}")
    for sym in re.findall(r"^(?:menu)?config (\w+)", (ROOT / "zephyr/Kconfig").read_text(), re.M):
        out.append(f"kconfig CONFIG_{sym}")
    for comp in re.findall(r'Csub="(\w+)"', (ROOT / "AntonyKasera.flexlib.pdsc").read_text()):
        out.append(f"pack AntonyKasera::Utility:flexlib:{comp}")
    for mk in sorted(ROOT.glob("flex*.mk")):
        if mk.name != "flexlib.mk":
            out.append(f"make FLEXLIB_LIBS {mk.stem[4:]}")
        for var in re.findall(r"^(\w+)\s*[:?]?=", mk.read_text(), re.M):
            if not var.endswith("_MK"):
                out.append(f"make ${var}")
    out.append(f"platformio {json.loads((ROOT / 'library.json').read_text())['name']}")
    return out


def converter():
    out = []
    src = (ROOT / "nn/tools/fnn_tflite.py").read_text()
    for opt in re.findall(r'add_argument\("(--[\w-]+)"', src):
        out.append(f"converter option {opt}")
    head = (ROOT / "bench/models/r2.h").read_text()
    for name in re.findall(r"#define (R2_\w+)", head):
        if name != "R2_H":
            out.append(f"converter macro {{NAME}}{name[2:]}")
    for decl in re.findall(r"^(\w[\w\s\*]*\br2_\w+\([^)]*\));", head, re.M):
        out.append("converter function " + squash(decl.replace("r2_", "{name}_").replace("R2_", "{NAME}_")))
    return out


def dump(args):
    lines = (functions(args.cc, args.headers) + macros(args.cc, args.headers) +
             doxygen(args.xml) + build_names() + converter())
    return sorted(set(lines))


LIBS = {"utils": "flexutils", "math": "flexmath", "dsp": "flexdsp", "nn": "flexnn"}
PREFIX_OWNERS = (("fx_", "flexutils"), ("FX_", "flexutils"), ("fu_", "flexutils"), ("FU_", "flexutils"),
                 ("fm_", "flexmath"), ("FM_", "flexmath"), ("fd_", "flexdsp"), ("FD_", "flexdsp"),
                 ("fnn_", "flexnn"), ("FNN_", "flexnn"))
KCONFIG_OWNERS = (("CRC", "flexutils"), ("MATH", "flexmath"), ("FFT", "flexdsp"), ("ROUND", "flexnn"))


def owner(line):
    """Returns the library whose promise covers the entry, or 'flexlib' for the repository."""
    kind, _, rest = line.partition(" ")
    if kind == "converter":
        return "flexnn"
    if kind in ("cmake", "pack", "make", "kconfig"):
        name = rest.split()[-1].lstrip("$")
        for lib, full in LIBS.items():
            if name in (f"flexlib::{lib}", f"AntonyKasera::Utility:flexlib:{full}", lib,
                        f"CONFIG_FLEXLIB_{lib.upper()}"):
                return full
        for key, full in KCONFIG_OWNERS if kind == "kconfig" else ():
            if key in name:
                return full
    if kind == "class":
        m = re.match(r"flexlib::(\w+)::", rest)
        return LIBS.get(m.group(1), "flexlib") if m else "flexlib"
    rest = rest.lstrip("$")
    name = re.match(r"[\w:]+", rest).group(0) if re.match(r"[\w:]+", rest) else rest
    for prefix, full in PREFIX_OWNERS:
        if name.startswith(prefix):
            return full
    return "flexlib"


def major(lib, ref=None):
    path = "arch/fx_version.h" if lib == "flexlib" else \
        {full: d for d, full in LIBS.items()}[lib] + "/CHANGELOG.md"
    text_ = subprocess.run(["git", "-C", str(ROOT), "show", f"{ref}:{path}"], capture_output=True,
                           text=True, check=True).stdout if ref else (ROOT / path).read_text()
    if lib == "flexlib":
        return int(re.search(r"FLEXLIB_VERSION_MAJOR (\d+)", text_).group(1))
    return int(re.search(r"^## (\d+)\.\d+\.\d+", text_, re.M).group(1))


def plural(n):
    return f"{n} entr{'y' if n == 1 else 'ies'}"


def internal_includes(headers):
    """Returns the public headers that include a file from internal/."""
    paths = [ROOT / h for h in headers] + sorted((ROOT / "cxx/include").rglob("*.hpp"))
    return [(p.relative_to(ROOT).as_posix(), m.group(1)) for p in paths
            for m in re.finditer(r'^\s*#\s*include\s+"([^"]*internal/[^"]*)"',
                                 p.read_text(), re.M)]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("headers", nargs="+", help="the public C headers")
    ap.add_argument("--cc", default="arm-none-eabi-gcc", help="the Arm GCC to read them with")
    ap.add_argument("--xml", default=str(ROOT / "build/doxygen/xml"), help="Doxygen's XML output")
    mode = ap.add_mutually_exclusive_group(required=True)
    mode.add_argument("--out", help="write the API to this file")
    mode.add_argument("--check", help="compare the API with this file")
    mode.add_argument("--compat", metavar="REF", help="compare the API with the baseline at this git ref")
    args = ap.parse_args(argv)
    bad = internal_includes(args.headers)
    for header, inc in bad:
        print(f"{header} includes {inc}, a file outside the API.")
    if bad:
        print("Move the declarations it uses into a public header.")
        return 1
    lines = dump(args)
    if args.out:
        Path(args.out).parent.mkdir(parents=True, exist_ok=True)
        Path(args.out).write_text("".join(f"{l}\n" for l in lines))
        print(f"{args.out}: {len(lines)} entries")
        return 0
    if args.check:
        old = Path(args.check).read_text().splitlines()
        gone, new = sorted(set(old) - set(lines)), sorted(set(lines) - set(old))
        if not gone and not new:
            print(f"{args.check} matches the tree ({plural(len(lines))}).")
            return 0
        for l in gone:
            print(f"- {l}")
        for l in new:
            print(f"+ {l}")
        print(f"{args.check} differs from the tree ({plural(len(gone))} removed or changed, "
              f"{len(new)} added). "
              "Run make api and commit the file with the change.")
        return 1
    shown = subprocess.run(["git", "-C", str(ROOT), "show", f"{args.compat}:api/flexlib.api"],
                           capture_output=True, text=True)
    if shown.returncode != 0:
        print(f"{args.compat} has no api/flexlib.api to compare against.")
        return 0
    gone = sorted(set(shown.stdout.splitlines()) - set(lines))
    broken = [l for l in gone if major(owner(l), args.compat) >= 1 and
              major(owner(l)) == major(owner(l), args.compat)]
    for l in broken:
        print(f"- {l}   ({owner(l)} {major(owner(l))}.x)")
    if broken:
        one = len(broken) == 1
        print(f"Since {args.compat}, {plural(len(broken))} of 1.x libraries "
              f"{'was' if one else 'were'} removed or changed. Restore "
              f"{'it, or deprecate it and remove it' if one else 'them, or deprecate them and remove them'} "
              "in the next major release.")
        return 1
    one = len(gone) == 1
    print(f"Since {args.compat}, {plural(len(gone))} {'was' if one else 'were'} removed or changed. "
          f"{'It does not break' if one else 'None of them breaks'} a 1.x library within its major version.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
