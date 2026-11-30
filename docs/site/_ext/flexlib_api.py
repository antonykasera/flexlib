"""API reference pages generated from the Doxygen XML, one per public header.

Each page holds the header's overview and its members in header order, under
a heading for each @name group. The pages are written to api/<library>/ before
Sphinx reads the sources, and a header added to DOCS_HEADERS appears without
an edit here.
"""
import re
import xml.etree.ElementTree as ET
from pathlib import Path

LIBS = [
    ("arch", "Shared layer", "arch/",
     "The single-instruction wrappers, attribute macros and assert under all four libraries.",
     ["fx_arch.h", "fx_version.h"]),
    ("utils", "flexutils", "utils/include/",
     "Bits, text, CRCs, rings, framing, debouncing and random numbers.",
     ["fu_bits.h", "fu_fmt.h", "fu_parse.h", "fu_crc.h", "fu_ring.h", "fu_cobs.h",
      "fu_debounce.h", "fu_rand.h"]),
    ("math", "flexmath", "math/include/",
     "Fixed-point arithmetic, functions in fixed point and float, vectors, quaternions and PID.",
     ["fm_fixed.h", "fm_sqrt.h", "fm_div.h", "fm_trig.h", "fm_atan.h", "fm_exp.h",
      "fm_float.h", "fm_linalg.h", "fm_quat.h", "fm_pid.h"]),
    ("dsp", "flexdsp", "dsp/include/",
     "Block arithmetic, filters, windows, tones, noise, FFTs, correlation, LMS, resampling and audio features.",
     ["fd_types.h", "fd_vec.h", "fd_fir.h", "fd_biquad.h", "fd_filt.h", "fd_window.h",
      "fd_tone.h", "fd_noise.h", "fd_fft.h", "fd_corr.h", "fd_lms.h", "fd_resample.h",
      "fd_mfcc.h"]),
    ("nn", "flexnn", "nn/include/",
     "int8 layers, requantisation, conversions, and the header that converted models include.",
     ["fnn.h", "fnn_types.h", "fnn_quant.h", "fnn_dense.h", "fnn_conv.h", "fnn_dwconv.h",
      "fnn_fused.h", "fnn_stream.h", "fnn_pool.h", "fnn_elem.h", "fnn_shape.h", "fnn_lut.h",
      "fnn_softmax.h", "fnn_convert.h"]),
]

DIRECTIVE = {"function": "doxygenfunction", "define": "doxygendefine",
             "typedef": "doxygentypedef", "enum": "doxygenenum",
             "variable": "doxygenvariable", "struct": "doxygenstruct",
             "union": "doxygenunion"}


def _inline(e):
    """The text of a Doxygen description element as MyST inline markup."""
    out = [e.text or ""]
    for c in e:
        if c.tag == "computeroutput":
            out.append("`" + "".join(c.itertext()) + "`")
        elif c.tag == "ref":
            text = "".join(c.itertext())
            out.append("{c:func}`" + text[:-2] + "`" if text.endswith("()") else "`" + text + "`")
        elif c.tag == "emphasis":
            out.append("*" + _inline(c) + "*")
        elif c.tag == "bold":
            out.append("**" + _inline(c) + "**")
        elif c.tag in ("linebreak",):
            out.append(" ")
        elif c.tag == "sp":
            out.append(" ")
        else:
            out.append(_inline(c))
        out.append(c.tail or "")
    return "".join(out)


def _blocks(desc):
    """Paragraphs and lists of a description, without the licence lines."""
    if desc is None:
        return []
    paras = []
    for p in desc.findall("para"):
        lists = p.findall("itemizedlist")
        text = re.sub(r"\s+", " ", _inline(p) if not lists else (p.text or "")).strip()
        if text and not text.startswith("Copyright (c)"):
            paras.append(text)
        for lst in lists:
            paras.append("\n".join("- " + re.sub(r"\s+", " ", _inline(li.find("para"))).strip()
                                   for li in lst.findall("listitem")))
    return paras


def _ranges(src):
    """(first line, last line, name) of each @name group in a header."""
    out, name, start = [], None, 0
    for i, line in enumerate(src.read_text().splitlines(), 1):
        m = re.search(r"@name (.+)", line)
        if m:
            name, start = m.group(1).strip(), i
        elif "@}" in line and name:
            out.append((start, i, name))
            name = None
    return out


def _members(xml_dir, cd, src):
    """(line, kind, name, group) for each public member, and the group texts."""
    items, groups = [], {}
    for s in cd.findall("sectiondef"):
        head = s.find("header")
        group = head.text.strip() if head is not None and head.text else None
        if group:
            groups[group] = _blocks(s.find("description"))
        for m in s.findall("memberdef"):
            items.append((int(m.find("location").get("line")), m.get("kind"),
                          m.find("name").text, group))
    for c in cd.findall("innerclass"):
        x = ET.parse(xml_dir / f"{c.get('refid')}.xml").getroot().find("compounddef")
        items.append((int(x.find("location").get("line")), x.get("kind"), c.text, "?"))
    items.sort()
    # Doxygen leaves structs out of @name groups. A struct takes the group its
    # line falls in, or else the group of the next member after it.
    ranges = _ranges(src)
    for i, (line, kind, name, group) in enumerate(items):
        if group == "?":
            inside = next((g for a, b, g in ranges if a <= line <= b), None)
            nxt = next((g for _, _, _, g in items[i + 1:] if g != "?"), None)
            items[i] = (line, kind, name, inside or nxt)
    return items, groups


def header_page(xml_dir, cd, path, root):
    name = cd.find("compoundname").text
    lines = [f"# {name}", "", f"Declared in `{path}`.", ""]
    brief = _blocks(cd.find("briefdescription"))
    lines += [b + "\n" for b in brief + _blocks(cd.find("detaileddescription"))]
    items, groups = _members(xml_dir, cd, root / path)
    # ungrouped members first, then the @name groups in header order
    items = [i for i in items if i[3] is None] + [i for i in items if i[3] is not None]
    current = None
    for _, kind, member, group in items:
        if group != current and group is not None:
            lines += [f"## {group}", ""]
            lines += [b + "\n" for b in groups.get(group, [])]
        current = group
        lines += [f"```{{{DIRECTIVE[kind]}}} {member}", "```", ""]
    return "\n".join(lines).rstrip() + "\n", (brief[0] if brief else "")


def generate(app):
    xml_dir = Path(app.config.breathe_projects["flexlib"])
    files = {}
    for f in xml_dir.glob("*_8h.xml"):
        cd = ET.parse(f).getroot().find("compounddef")
        files[cd.find("compoundname").text] = (cd, cd.find("location").get("file"))
    out = Path(app.srcdir) / "api"
    for lib, title, prefix, intro, order in LIBS:
        mine = sorted(n for n, (_, p) in files.items() if p.startswith(prefix))
        names = [n for n in order if n in mine] + [n for n in mine if n not in order]
        rows = []
        for n in names:
            cd, path = files[n]
            text, brief = header_page(xml_dir, cd, path, Path(app.srcdir).parents[1])
            _write(out / lib / (n[:-2] + ".md"), text)
            rows.append(f"| [`{n}`]({n[:-2]}.md) | {brief.rstrip('.')} |")
        toc = "\n".join(n[:-2] for n in names)
        _write(out / lib / "index.md",
               f"# {title}\n\n{intro}\n\n| Header | Contents |\n| --- | --- |\n" +
               "\n".join(rows) + f"\n\n```{{toctree}}\n:hidden:\n\n{toc}\n```\n")


def _write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


def setup(app):
    app.connect("builder-inited", generate)
    return {"parallel_read_safe": True}
