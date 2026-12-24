#!/usr/bin/env python3
"""Write docs/results/stack.md from GCC's .ci files and the objects next to them."""
import collections
import re
import subprocess
import sys

API = "api/flexlib.api"
INDIRECT = "__indirect_call"


def address_taken(objdump, obj):
    text = subprocess.run([objdump, "-r", obj], check=True,
                          capture_output=True, text=True).stdout
    return set(re.findall(r"R_ARM_\w*ABS\w*\s+(?:\.text\.)?([\w.]+)", text))


def read(objdump, objs):
    size, calls = {}, collections.defaultdict(set)
    for obj in objs:
        with open(re.sub(r"o$", "ci", obj), encoding="utf-8") as f:
            text = f.read()
        titles, indirect = {}, set()
        for name, label in re.findall(r'node: \{ title: "([^"]*)" label: "([^"]*)"', text):
            match = re.search(r"(\d+) bytes \(static\)", label)
            if match:
                size[name] = int(match[1])
                titles[name.rpartition(":")[2]] = name
        for name, target in re.findall(r'sourcename: "([^"]*)" targetname: "([^"]*)"', text):
            calls[name].add(target)
            if target == INDIRECT:
                indirect.add(name)
        # the .ci files do not name the functions that a pointer can reach
        if indirect:
            targets = {titles.get(name, name) for name in address_taken(objdump, obj)}
        for name in indirect:
            calls[name] |= targets
    return size, calls


def deepest(name, size, calls, path=()):
    if name in path:
        return 0
    path = (*path, name)
    return size.get(name, 0) + max(
        (deepest(callee, size, calls, path) for callee in calls.get(name, ())), default=0)


def main():
    objdump, version, objs = sys.argv[1], sys.argv[2], sys.argv[3:]
    with open(API, encoding="utf-8") as f:
        public = set(re.findall(r"\b(\w+)\(", f.read()))
    use = collections.defaultdict(dict)
    for core in ("m3", "m4"):
        size, calls = read(objdump, [o for o in objs if f"/stack/{core}/" in o])
        for name in public & size.keys():
            use[name][core] = deepest(name, size, calls)
    print(f"""# Stack use

Written by `make stack` with GCC {version} at `-O2`. The figures include the
library functions that a function calls. They leave out callbacks and the
compiler's runtime functions, such as software float and 64-bit division.

| Function | Cortex-M3 (bytes) | Cortex-M4 (bytes) |
|---|---|---|""")
    for name, row in sorted(use.items(), key=lambda item: (-item[1]["m4"], item[0])):
        print(f"| {name} | {row['m3']} | {row['m4']} |")


if __name__ == "__main__":
    main()
