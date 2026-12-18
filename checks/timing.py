"""PC816's timing-budget check (design D17).

Reads the figures and paths in `timing-figures.toml`, computes each path's margin, and fails when:
- a margin is negative, unless the path is marked pending, or
- a path depends on a figure that isn't verified, unless the figure is marked pending.

A figure is verified when every part of its source tag is one of:
- a citation whose key is defined in `parts/sources.md` or the guide's `sources.md`
- `decided: ...`
- `measured: ...`

`inference`, an empty tag and an unknown key all count as unverified.

Pending marks what only a later change can settle, such as a figure measured on the first board:
- A figure with `pending = "<change>"` must be unverified. A path that uses it, and no other
  unverified figure, is reported PENDING instead of UNVERIFIED.
- A path with `pending = "<change>"` may have a negative margin: it is reported PENDING instead of
  FAIL. It must use at least one pending figure, so a failure is excused only while the
  measurement that decides it is outstanding.

Two kinds of reserve are taken from margins, both listed under `[global]`:
- `subtract_from_every_margin`: terms taken from every path, except one that sets `skew_reserve = false`.
- `subtract_when_using`: a table from a name to terms taken from every path that uses that name,
  directly or through derived quantities, whether or not the path sets `skew_reserve = false`.

Usage:
    uv run checks/timing.py [FIGURES.toml]

Exit status: 0 when no path is FAIL or UNVERIFIED (PENDING paths are allowed), 1 otherwise,
2 when the file itself is invalid.
"""

from __future__ import annotations

import ast
import math
import re
import sys
import tomllib
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_FIGURES = Path(__file__).with_name("timing-figures.toml")
DEFAULT_SOURCE_INDEXES = (
    ROOT / "parts" / "sources.md",
    ROOT / "docs" / "vdp-uart-guide" / "sources.md",
)

_KEY_HEADING = re.compile(r"^#{3,4} ([A-Z][A-Z0-9]*-[A-Z0-9]+)\s*$", re.MULTILINE)
_KEY_TABLE_ROW = re.compile(r"^\| ([A-Z][A-Z0-9]*-[A-Z0-9]+) \|", re.MULTILINE)
_CITATION = re.compile(r"^([A-Z][A-Z0-9]*-[A-Z0-9]+) \S.*$")
_FUNCTIONS = {"min": min, "max": max, "ln": math.log}
KINDS = ("at_least", "at_most")


@dataclass
class Reserve:
    """The `[global]` reserves: terms taken from every margin, and terms taken when a path uses a name."""

    every: list[str] = field(default_factory=list)
    when_using: dict[str, list[str]] = field(default_factory=dict)


class FiguresError(ValueError):
    """The figures file is malformed: a bad expression, an unknown name, a cycle."""


def known_keys(indexes) -> set[str]:
    """Return the source keys defined in the given sources.md files."""
    keys: set[str] = set()
    for index in indexes:
        text = Path(index).read_text(encoding="utf-8")
        keys.update(_KEY_HEADING.findall(text))
        keys.update(_KEY_TABLE_ROW.findall(text))
    return keys


def check_source(source: str, keys: set[str]) -> str | None:
    """Return why a source tag doesn't verify a figure, or None if it does."""
    tag = source.strip()
    if not (tag.startswith("[") and tag.endswith("]")) or len(tag) < 3:
        return "no source tag"
    for part in (p.strip() for p in tag[1:-1].split(";")):
        if part == "inference":
            return "tagged [inference]"
        if part.startswith(("decided: ", "measured: ")):
            continue
        cited = _CITATION.match(part)
        if not cited:
            return f"unrecognized source {part!r}"
        if cited.group(1) not in keys:
            return f"unknown source key {cited.group(1)}"
    return None


@dataclass
class Figure:
    name: str
    value: float
    source: str
    problem: str | None  # None when verified
    pending: str | None = None  # the change that will settle it


@dataclass
class PathResult:
    name: str
    kind: str
    have: float
    need: float
    margin: float
    unverified: list[str] = field(default_factory=list)
    note: str = ""
    pending_figures: list[str] = field(default_factory=list)
    pending: str | None = None  # set when the path itself is marked pending

    @property
    def status(self) -> str:
        if self.margin < 0 and not self.pending:
            return "FAIL"
        if self.unverified:
            return "UNVERIFIED"
        if self.margin < 0 or self.pending_figures:
            return "PENDING"
        return "ok"


class _Evaluator:
    """Evaluates the arithmetic in derived quantities and paths, and records the names each one uses.

    The names recorded are the figures and the derived quantities, so a path can be asked whether it uses either.
    """

    def __init__(self, figures: dict[str, Figure], derived: dict[str, str]):
        self.figures = figures
        self.derived = derived
        self._cache: dict[str, tuple[float, frozenset[str]]] = {}
        self._active: set[str] = set()

    def name(self, name: str) -> tuple[float, frozenset[str]]:
        if name in self.figures:
            return self.figures[name].value, frozenset({name})
        if name in self._cache:
            return self._cache[name]
        if name not in self.derived:
            raise FiguresError(f"unknown name {name!r}")
        if name in self._active:
            raise FiguresError(f"derived quantity {name!r} depends on itself")
        self._active.add(name)
        try:
            result = self.expression(self.derived[name], f"derived {name!r}")
        finally:
            self._active.discard(name)
        result = (result[0], result[1] | {name})
        self._cache[name] = result
        return result

    def expression(self, text: str, where: str) -> tuple[float, frozenset[str]]:
        try:
            tree = ast.parse(str(text), mode="eval")
        except SyntaxError as error:
            raise FiguresError(f"{where}: bad expression {text!r}: {error.msg}") from None
        return self._node(tree.body, where)

    def _node(self, node: ast.AST, where: str) -> tuple[float, frozenset[str]]:
        if isinstance(node, ast.Constant) and isinstance(node.value, (int, float)) and not isinstance(node.value, bool):
            return float(node.value), frozenset()
        if isinstance(node, ast.Name):
            return self.name(node.id)
        if isinstance(node, ast.UnaryOp) and isinstance(node.op, (ast.USub, ast.UAdd)):
            value, used = self._node(node.operand, where)
            return (-value if isinstance(node.op, ast.USub) else value), used
        if isinstance(node, ast.BinOp) and isinstance(node.op, (ast.Add, ast.Sub, ast.Mult, ast.Div)):
            left, used_left = self._node(node.left, where)
            right, used_right = self._node(node.right, where)
            if isinstance(node.op, ast.Add):
                value = left + right
            elif isinstance(node.op, ast.Sub):
                value = left - right
            elif isinstance(node.op, ast.Mult):
                value = left * right
            else:
                value = left / right
            return value, used_left | used_right
        if (
            isinstance(node, ast.Call)
            and isinstance(node.func, ast.Name)
            and node.func.id in _FUNCTIONS
            and node.args
            and not node.keywords
        ):
            values, used = [], frozenset()
            for arg in node.args:
                value, arg_used = self._node(arg, where)
                values.append(value)
                used |= arg_used
            return float(_FUNCTIONS[node.func.id](*values)), used
        raise FiguresError(f"{where}: unsupported expression {ast.unparse(node)!r}")


def load(figures_path, source_indexes=DEFAULT_SOURCE_INDEXES):
    """Load a figures file and return (figures, derived, paths, reserve)."""
    data = tomllib.loads(Path(figures_path).read_text(encoding="utf-8"))
    keys = known_keys(source_indexes)
    figures: dict[str, Figure] = {}
    for name, entry in data.get("figures", {}).items():
        if not isinstance(entry, dict) or "value" not in entry:
            raise FiguresError(f"figure {name!r} needs a value")
        source = str(entry.get("source", ""))
        problem = check_source(source, keys)
        pending = entry.get("pending")
        if pending is not None and problem is None:
            raise FiguresError(f"figure {name!r} is verified by {source}, so it can't be pending: remove `pending`")
        figures[name] = Figure(name, float(entry["value"]), source, problem, str(pending) if pending is not None else None)
    derived = {name: str(text) for name, text in data.get("derived", {}).items()}
    clash = set(derived) & set(figures)
    if clash:
        raise FiguresError(f"names used as both figure and derived quantity: {sorted(clash)}")
    paths = data.get("path", [])
    for path in paths:
        for required in ("name", "have", "need", "kind"):
            if required not in path:
                raise FiguresError(f"a path is missing {required!r}: {path}")
        if path["kind"] not in KINDS:
            raise FiguresError(f"path {path['name']!r}: kind must be one of {KINDS}")
    section = data.get("global", {})
    when_using = section.get("subtract_when_using", {})
    if not isinstance(when_using, dict) or not all(isinstance(t, list) for t in when_using.values()):
        raise FiguresError("subtract_when_using must map each name to a list of terms")
    reserve = Reserve(
        every=list(section.get("subtract_from_every_margin", [])),
        when_using={str(k): [str(t) for t in v] for k, v in when_using.items()},
    )
    return figures, derived, paths, reserve


def _sum_terms(ev: _Evaluator, terms) -> tuple[float, frozenset[str]]:
    total, used = 0.0, frozenset()
    for term in terms:
        value, term_used = ev.name(term)
        total += value
        used |= term_used
    return total, used


def evaluate(figures, derived, paths, reserve: Reserve) -> list[PathResult]:
    """Compute every path's margin."""
    ev = _Evaluator(figures, derived)
    every, every_used = _sum_terms(ev, reserve.every)
    for trigger in reserve.when_using:
        ev.name(trigger)  # an unknown name is a file error even if no path uses it
    when_using = {trigger: _sum_terms(ev, terms) for trigger, terms in reserve.when_using.items()}
    results = []
    for path in paths:
        have, used_have = ev.expression(path["have"], f"path {path['name']!r} have")
        need, used_need = ev.expression(path["need"], f"path {path['name']!r} need")
        margin = (have - need) if path["kind"] == "at_least" else (need - have)
        used = used_have | used_need
        for trigger, (value, term_used) in when_using.items():
            if trigger in used_have | used_need:
                margin -= value
                used |= term_used
        # A path worked from the parts' absolute limits, with no distributor
        # output in it, opts out of the every-margin reserve with skew_reserve = false.
        if path.get("skew_reserve", True):
            margin -= every
            used |= every_used
        used_figures = [n for n in used if n in figures]
        unverified = sorted(n for n in used_figures if figures[n].problem and not figures[n].pending)
        pending_figures = sorted(n for n in used_figures if figures[n].pending)
        path_pending = path.get("pending")
        if path_pending is not None and not pending_figures:
            raise FiguresError(f"path {path['name']!r} is pending but uses no pending figure")
        results.append(
            PathResult(
                path["name"],
                path["kind"],
                have,
                need,
                margin,
                unverified,
                path.get("note", ""),
                pending_figures,
                str(path_pending) if path_pending is not None else None,
            )
        )
    return results


def run(figures_path=DEFAULT_FIGURES, source_indexes=DEFAULT_SOURCE_INDEXES, out=sys.stdout) -> int:
    """Check every path, print a report, and return the exit status."""
    try:
        figures, derived, paths, reserve = load(figures_path, source_indexes)
        results = evaluate(figures, derived, paths, reserve)
    except (FiguresError, tomllib.TOMLDecodeError, OSError) as error:
        print(f"error: {error}", file=out)
        return 2
    width = max((len(r.name) for r in results), default=4)
    print(f"{'status':<10} {'margin':>9}  {'path':<{width}}  have / need (ns)", file=out)
    for r in results:
        relation = ">=" if r.kind == "at_least" else "<="
        print(f"{r.status:<10} {r.margin:>9.1f}  {r.name:<{width}}  {r.have:.1f} {relation} {r.need:.1f}", file=out)
    used = sorted({n for r in results for n in r.unverified})
    if used:
        print("\nUnverified figures the paths use:", file=out)
        for name in used:
            figure = figures[name]
            print(f"  {name} = {figure.value:g}: {figure.problem} ({figure.source or 'no tag'})", file=out)
    waiting = sorted({n for r in results for n in r.pending_figures})
    if waiting:
        print("\nPending figures, each awaiting the change named:", file=out)
        for name in waiting:
            figure = figures[name]
            print(f"  {name} = {figure.value:g}: {figure.pending}", file=out)
    excused = [r for r in results if r.pending and r.margin < 0]
    if excused:
        print("\nPending paths with a negative margin:", file=out)
        for r in excused:
            print(f"  {r.name}: {r.margin:.1f} ns, awaiting {r.pending}", file=out)
    failed = sum(r.status == "FAIL" for r in results)
    unverified = sum(r.status == "UNVERIFIED" for r in results)
    pending = sum(r.status == "PENDING" for r in results)
    print(f"\n{len(results)} paths: {failed} failing, {unverified} unverified, {pending} pending.", file=out)
    return 0 if failed == 0 and unverified == 0 else 1


def main(argv: list[str]) -> int:
    figures_path = Path(argv[1]) if len(argv) > 1 else DEFAULT_FIGURES
    return run(figures_path)


if __name__ == "__main__":
    sys.exit(main(sys.argv))
