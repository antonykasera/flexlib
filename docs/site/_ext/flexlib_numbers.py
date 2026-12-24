"""Numbers on the pages, read from the generated files.

{cy}`case` is the median of a bench case in the board's results file, warm,
or cold with `case @ cold`. {acc}`a; b; ...` is the max of the row of the
board's accuracy file whose leading cells are a, b, ...; `@ column` names
another column. In a table with a ratio column, a ratio is the column
before it over the cycles column. A key that matches no row, or more than
one, fails the build. {bm}`build` is the rest of a line of the bench conditions.
The board is the STM32F103 unless a bench-board directive earlier in the
page names another, and a key ending in `@ h562` reads that board's files.
{stack}`function @ cortex-m4` is the stack use of a function on that core.

The bench-rows directive lists the rows of one header's functions, and of
the cases whose names start with a line of its content (a line ending in $
must match whole). The build warns about a row on no page or on two,
except for candidates and kernels.
"""

import re
import xml.etree.ElementTree as ET
from pathlib import Path

from docutils import nodes
from sphinx.util import logging
from sphinx.util.docutils import SphinxDirective

logger = logging.getLogger(__name__)

ROOT = Path(__file__).resolve().parents[3]
BOARDS = {
    "f103": (ROOT / "docs/results/f103.md", ROOT / "docs/accuracy.md",
             "Cold: calls start from a flushed flash cache."),
    "h562": (ROOT / "docs/results/h562.md", ROOT / "docs/accuracy-fpu.md",
             "Cold: calls start from an invalidated instruction cache."),
}
STACK = ROOT / "docs/results/stack.md"

_cache = {}


def _tables(path):
    """Each markdown table of a file as (header, rows), header lowercased. A
    bare | in a case name (|x|, older bench files) stays in the name."""
    return _tables_of(path.read_text().splitlines())


def _tables_of(lines):
    tables, header = [], None
    for line in lines:
        if not line.startswith("|"):
            header = None
            continue
        cells = re.split(r"(?<!\\)\|", line.strip()[1:-1])
        if header is not None and len(cells) > len(header):
            k = len(cells) - len(header) + 1
            cells[:k] = ["|".join(cells[:k])]
        cells = [c.strip().replace("\\|", "|") for c in cells]
        if header is None:
            header = [c.lower() for c in cells]
            tables.append((header, []))
        elif not set("".join(cells)) <= set("-: "):
            tables[-1][1].append(cells)
    return tables


def _data(path):
    mtime = path.stat().st_mtime
    if _cache.get(path, (None,))[0] != mtime:
        _cache[path] = (mtime, _tables(path))
    return _cache[path][1]


def board(env):
    return env.temp_data.get("fl_board", "f103")


def bench(key, path):
    label, _, mode = (s.strip() for s in key.partition("@"))
    column = "median" if mode == "cold" else None
    hits = []
    for header, rows in _data(path):
        if header[:2] != ["case", "impl"]:
            continue
        cold = "warm median" in header
        if (mode == "cold") != cold:
            continue
        col = header.index(column or "median")
        hits += [r[col] for r in rows if r[0] == label]
    return hits


def accuracy(key, path):
    parts, _, column = key.partition("@")
    parts = [p.strip() for p in parts.split(";")]
    column = column.strip().lower() or "max"
    hits = []
    for header, rows in _data(path):
        if column not in header:
            continue
        col = header.index(column)
        hits += [r[col] for r in rows if r[:len(parts)] == parts]
    return hits


def stack(key, path):
    name, core = (s.strip() for s in key.split("@"))
    header, rows = _data(path)[0]
    col = header.index(f"{core} (bytes)")
    return [r[col] for r in rows if r[0] == name]


def number(text):
    """A cell as the page shows it: 4.04e+04 as 40400, 1.27e+07 as 1.27 10^7."""
    m = re.fullmatch(r"([+-]?[\d.]+)e([+-]\d+)", text)
    if not m:
        return text
    mant, exp = m.group(1), int(m.group(2))
    if 0 <= exp < 5:
        v = float(text)
        return str(int(v)) if v == int(v) else repr(v)
    return f"{mant} 10^{exp}"


def _role(lookup, which):
    def role(name, rawtext, text, lineno, inliner, options=None, content=None):
        env = inliner.document.settings.env
        key, _, last = text.rpartition("@")
        where = last.strip()
        if key and where in BOARDS:
            text = key.strip()
        else:
            where = board(env)
        path = STACK if which is None else BOARDS[where][which]
        env.note_dependency(str(path))
        hits = lookup(text, path)
        if len(hits) != 1:
            what = "no row" if not hits else f"{len(hits)} rows"
            msg = inliner.reporter.error(
                f"{name}: {what} for {text!r} in {path.relative_to(ROOT)}",
                line=lineno)
            return [inliner.problematic(rawtext, rawtext, msg)], [msg]
        shown = number(hits[0])
        node = nodes.inline(rawtext, shown, classes=["fl-data"])
        try:
            node["fl_value"] = float(hits[0])
        except ValueError:
            pass
        return [node], []
    return role


def _cell_value(entry):
    data = list(entry.findall(lambda n: isinstance(n, nodes.inline)
                              and "fl-data" in n["classes"]))
    return data[0].get("fl_value") if len(data) == 1 else None


def ratios(doctree):
    for table in doctree.findall(nodes.table):
        head = next(table.findall(nodes.thead), None)
        body = next(table.findall(nodes.tbody), None)
        if head is None or body is None:
            continue
        names = [e.astext().strip().lower() for e in head.findall(nodes.entry)]
        if "ratio" not in names or "cycles" not in names:
            continue
        r, c = names.index("ratio"), names.index("cycles")
        for row in body.findall(nodes.row):
            entries = list(row.findall(nodes.entry))
            if entries[r].astext().strip():
                logger.warning("ratio typed in a table; leave it empty",
                               location=entries[r])
                continue
            base, ours = _cell_value(entries[r - 1]), _cell_value(entries[c])
            if base is not None and ours:
                para = next(entries[r].findall(nodes.paragraph), None)
                if para is None:
                    para = nodes.paragraph()
                    entries[r] += para
                para += nodes.Text(f"{base / ours:.2f}")


def bench_meta(key, path):
    """The rest of the first `- key ...` line of the bench file."""
    for line in path.read_text().splitlines():
        if line.startswith(f"- {key}"):
            return [line[len(key) + 2:].lstrip(": ")]
    return []


SKIP_IMPL = {"candidate", "kernel"}
_FIRST = re.compile(r"(?:f[udmx]|fnn)_[a-z0-9_]+")


def bench_rows(name):
    """(id, cells, cold) for the case rows of a board. The id is the board
    and the row's place in the file."""
    out = []
    for t, (header, rows) in enumerate(_data(BOARDS[name][0])):
        if header[:2] != ["case", "impl"]:
            continue
        cold = "warm median" in header
        out += [((name, t, r), dict(zip(header, cells)), cold)
                for r, cells in enumerate(rows)]
    return out


def load_owners(app):
    """Function name to the header that declares it, from the Doxygen XML."""
    xml_dir = Path(app.config.breathe_projects[app.config.breathe_default_project])
    owners = {}
    for f in xml_dir.glob("*_8h.xml"):
        root = ET.parse(f).getroot()
        name = root.findtext("compounddef/compoundname")
        for m in root.iter("memberdef"):
            if m.get("kind") == "function":
                owners[m.findtext("name")] = name
    app.env.fl_owners = owners


def _case_cell(case):
    m = _FIRST.match(case)
    para = nodes.paragraph()
    if m:
        para += nodes.literal(m.group(0), m.group(0), classes=["fl-fn"])
        case = case[m.end():]
    # Converter options stay literal, or smartquotes turns -- into a dash.
    for i, part in enumerate(re.split(r"(--[a-z-]+)", case)):
        para += nodes.literal(part, part) if i % 2 else nodes.Text(part)
    return para


def _table(columns, rows):
    table = nodes.table(classes=["fl-bench"])
    group = nodes.tgroup(cols=len(columns))
    table += group
    for _ in columns:
        group += nodes.colspec(colwidth=1)
    head, body = nodes.thead(), nodes.tbody()
    group += head
    group += body
    row = nodes.row()
    head += row
    for title, _key, numeric in columns:
        entry = nodes.entry(classes=["text-right"] if numeric else [])
        entry += nodes.paragraph(text=title)
        row += entry
    for cells in rows:
        row = nodes.row()
        body += row
        for _title, key, numeric in columns:
            entry = nodes.entry(classes=["text-right"] if numeric else [])
            entry += (_case_cell(cells[key]) if key == "case"
                      else nodes.paragraph(text=cells[key]))
            row += entry
    return table


WARM = [("case", "case", False), ("impl", "impl", False),
        ("min", "min", True), ("median", "median", True), ("max", "max", True)]
COLD = [("case", "case", False), ("impl", "impl", False),
        ("warm", "warm median", True), ("cold min", "min", True),
        ("cold median", "median", True), ("cold max", "max", True)]


class BenchBoard(SphinxDirective):
    """Names the board whose files the rest of the page reads."""
    required_arguments = 1

    def run(self):
        if self.arguments[0] not in BOARDS:
            logger.warning(f"bench-board: no board {self.arguments[0]!r}",
                           location=self.get_location())
        else:
            self.env.temp_data["fl_board"] = self.arguments[0]
        return []


class BenchRows(SphinxDirective):
    optional_arguments = 1
    has_content = True

    def run(self):
        env = self.env
        name = board(env)
        env.note_dependency(str(BOARDS[name][0]))
        header = self.arguments[0] if self.arguments else None
        lines = [l.strip() for l in self.content if l.strip() and not l.strip().startswith("!")]
        # A line "!text" keeps rows whose case contains text off this table.
        skip = [l.strip()[1:] for l in self.content if l.strip().startswith("!")]
        used = set()
        owners = getattr(env, "fl_owners", {})
        warm, cold = [], []
        claims = env.fl_claims.setdefault(env.docname, [])
        for rid, cells, is_cold in bench_rows(name):
            if cells["impl"] in SKIP_IMPL:
                continue
            case = cells["case"]
            if any(s in case for s in skip):
                continue
            m = _FIRST.match(case)
            hit = [l for l in lines if (case == l[:-1] if l.endswith("$")
                                        else case.startswith(l))]
            used.update(hit)
            if not hit and not (header and m and owners.get(m.group(0)) == header):
                continue
            (cold if is_cold else warm).append(cells)
            claims.append(rid)
        for l in lines:
            if l not in used:
                logger.warning(f"bench-rows: no row for {l!r}",
                               location=self.get_location())
        if not warm and not cold:
            logger.warning(f"bench-rows: no rows for {header!r}",
                           location=self.get_location())
        out = [_table(WARM, warm)] if warm else []
        if cold:
            para = nodes.paragraph(text=BOARDS[name][2])
            out += [para, _table(COLD, cold)]
        return out


def accuracy_sections(path):
    """{section title: [(header, rows)]} for the ## sections of an accuracy file."""
    out, title, chunk = {}, None, []
    for line in path.read_text().splitlines() + ["## end"]:
        if line.startswith("## "):
            if title:
                out[title] = _tables_of(chunk)
            title, chunk = line[3:].strip(), []
        else:
            chunk.append(line)
    return out


class AccuracyRows(SphinxDirective):
    """The tables of one section of docs/accuracy.md, as they are."""
    required_arguments = 1
    final_argument_whitespace = True

    def run(self):
        path = BOARDS[board(self.env)][1]
        self.env.note_dependency(str(path))
        tables = accuracy_sections(path).get(self.arguments[0])
        if not tables:
            logger.warning(f"accuracy-rows: no section {self.arguments[0]!r}",
                           location=self.get_location())
            return []
        out = []
        for header, rows in tables:
            cols = [(h, h, h in ("max", "mean", "bias")) for h in header]
            out.append(_table(cols, [dict(zip(header, r)) for r in rows]))
        return out


def purge_claims(app, env, docname):
    getattr(env, "fl_claims", {}).pop(docname, None)


def merge_claims(app, env, docnames, other):
    for d in docnames:
        if d in getattr(other, "fl_claims", {}):
            env.fl_claims[d] = other.fl_claims[d]


def init_claims(app, env, docnames):
    if not hasattr(env, "fl_claims"):
        env.fl_claims = {}


def check_claims(app, env):
    count = {}
    for ids in env.fl_claims.values():
        for rid in ids:
            count[rid] = count.get(rid, 0) + 1
    for name in BOARDS:
        for rid, cells, _cold in bench_rows(name):
            if cells["impl"] in SKIP_IMPL or count.get(rid, 0) == 1:
                continue
            logger.warning(f"{name} bench row {cells['case']!r} ({cells['impl']}) "
                           f"is on {count.get(rid, 0)} results tables, not 1")


def setup(app):
    app.add_role("cy", _role(bench, 0))
    app.add_role("acc", _role(accuracy, 1))
    app.add_role("bm", _role(bench_meta, 0))
    app.add_role("stack", _role(stack, None))
    app.add_directive("bench-board", BenchBoard)
    app.add_directive("bench-rows", BenchRows)
    app.add_directive("accuracy-rows", AccuracyRows)
    app.connect("builder-inited", load_owners)
    app.connect("env-before-read-docs", init_claims)
    app.connect("env-purge-doc", purge_claims)
    app.connect("env-merge-info", merge_claims)
    app.connect("env-check-consistency", check_claims)
    app.connect("doctree-read", lambda app, doctree: ratios(doctree))
    return {"parallel_read_safe": True, "parallel_write_safe": True}
