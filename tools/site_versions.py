#!/usr/bin/env python3
# @file site_versions.py
# @brief Write the version list and the root redirect of the published site
#
# Copyright (c) 2026 Antony Kasera
# SPDX-License-Identifier: Apache-2.0

import argparse
import json
import re
from pathlib import Path

REDIRECT = """<!doctype html>
<meta charset="utf-8">
<title>flexlib</title>
<link rel="canonical" href="{url}">
<meta http-equiv="refresh" content="0; url={url}">
<p><a href="{url}">flexlib {version}</a></p>
"""


def versions(root):
    names = [d.name for d in root.iterdir()
             if d.is_dir() and re.fullmatch(r"\d+\.\d+\.\d+", d.name)]
    return sorted(names, key=lambda v: tuple(map(int, v.split("."))), reverse=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root", type=Path, help="the site tree, one directory per release")
    ap.add_argument("url", help="the site's base URL, ending in /")
    args = ap.parse_args()

    found = versions(args.root)
    if not found:
        raise SystemExit(f"{args.root}: no release directories")
    entries = []
    for v in found:
        entry = {"name": v, "version": v, "url": f"{args.url}{v}/"}
        if v == found[0]:
            entry["name"] = f"{v} (latest)"
            entry["preferred"] = True
        entries.append(entry)
    (args.root / "switcher.json").write_text(json.dumps(entries, indent=2) + "\n")
    (args.root / "index.html").write_text(
        REDIRECT.format(url=f"{args.url}{found[0]}/", version=found[0]))
    print(f"{args.root}: {', '.join(found)}")


if __name__ == "__main__":
    main()
