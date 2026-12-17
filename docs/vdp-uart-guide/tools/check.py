# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
"""Check the VDP and UART development guide (OpenSpec change vdp-uart-dev-guide, design D7).

Run from the repo root:   uv run docs/dev-guide/tools/check.py
or inside a packed bundle: python3 tools/check.py

It prints one line per finding, `file:line: [check] message`, and exits 1 if there are any. The checks:

  lines   the index is at most 150 lines, every other file at most 400
  shape   a topic file opens with its title, a summary of at most five lines, then `## Rules`; no
          heading repeats in a file; the index links to every file
  links   relative links and #anchors resolve, and none leaves the guide
  keys    every cited source key is defined in sources.md, every defined key is cited, and each
          one's document is on disk
  tags    tags are well formed; [inference] appears only in the 65C816 checklist or under a
          heading ending "(inference)"; every paragraph, list item and table in a topic file
          carries a tag
  rules   every rule in rules.md has an ID, a tag and a link, and is listed by a topic file; every
          rule a topic file lists is in rules.md
  paths   no path into this repo (firmware/, docs/, ...), and every `reference/...` path exists
  leaks   nothing secret-shaped, no home-directory path, internal host name or private address,
          and none of the owner's identifiers, read at run time from git config, $USER, the host
          name and the gitignored tools/deny.txt, so they are never written down here

In this repo the guide is docs/dev-guide/, its documents are under docs/datasheets/ and its reference
code under firmware/ and bench/. In a bundle (a folder with a STAMP file) all of them are inside it.
"""

from __future__ import annotations

import argparse
import os
import re
import socket
import subprocess
import sys
from dataclasses import dataclass, field
from pathlib import Path

INDEX = "README.md"
RULES = "rules.md"
SOURCES = "sources.md"
SPECIAL = {INDEX, RULES, SOURCES}
INDEX_LIMIT = 150
FILE_LIMIT = 400
SUMMARY_LIMIT = 5
INFERENCE_FILES = {"65c816/checklist.md"}
SKIP_DIRS = {"out", "tools", "reference", "datasheets"}
INSTALL_PATH = "docs/vdp-uart-guide/"  # where a new repo puts the bundle (the index's import line)

# Bundle path under reference/ -> path in this repo. pack.py copies by this map.
REFERENCE_MAP = {
    "vdp_core": "firmware/lib/vdp_core",
    "vdp_driver": "firmware/lib/vdp_driver",
    "term_core": "firmware/lib/term_core",
    "render.py": "bench/src/vdp_bench/render.py",
    "test": "firmware/test",
}

KEY_RE = re.compile(r"^[A-Z][A-Z0-9]*(?:-[A-Z0-9]+)+$")
RULE_ID_RE = re.compile(r"\*\*([A-Z][A-Z0-9]*-\d+)\.\*\*")
BRACKET_RE = re.compile(r"(?<![!\]\\])\[([^\[\]\n]+)\](?![(\[])")
LINK_DEF_RE = re.compile(r"^\s*\[[^\]]+\]:\s", re.M)
LINK_RE = re.compile(r"(?<!!)\[([^\]\n]*)\]\(([^)\s]+)(?:\s+\"[^\"]*\")?\)")
HEADING_RE = re.compile(r"^(#{1,6})\s+(.*?)\s*#*\s*$")
FENCE_RE = re.compile(r"^\s*(```|~~~)")
ITEM_RE = re.compile(r"^(?:[-*+]|\d+\.)\s")
CODE_SPAN_RE = re.compile(r"(`+)(.+?)\1")
DATE_RE = re.compile(r"\d{4}-\d{2}-\d{2}")
REPO_PATH_RE = re.compile(
    r"(?<![\w./-])(?:docs|firmware|bench|hardware|mechanical|openspec|captures|\.blog|\.claude)/[\w.-]*"
)
BUNDLE_CODE_RE = re.compile(r"`((?:reference|datasheets)/[^`\s]*)`")

LEAK_PATTERNS = [
    ("a private key", re.compile(r"-----BEGIN [A-Z ]*PRIVATE KEY-----")),
    (
        "a secret assignment",
        re.compile(
            r"\b[A-Z0-9_]*(?:API_KEY|SECRET|TOKEN|PASSWORD|PASSWD)[A-Z0-9_]*\s*[:=]\s*['\"]?[A-Za-z0-9_\-./+]{8,}"
        ),
    ),
    (
        "an access token",
        re.compile(
            r"\b(?:sk-[A-Za-z0-9_-]{16,}|gh[pousr]_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]{20,}"
            r"|xox[abprs]-[A-Za-z0-9-]{10,}|AKIA[0-9A-Z]{16})"
        ),
    ),
    ("a home-directory path", re.compile(r"/Users/|/home/|[A-Za-z]:\\Users\\|(?<![\w.~])~/|/private/(?:var|tmp)/")),
    (
        "an internal host name",
        re.compile(r"\b[a-z0-9-]+(?:\.[a-z0-9-]+)*\.(?:internal|local|lan|corp|home\.arpa)\b", re.I),
    ),
    ("a UUID-shaped value", re.compile(r"\b[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}\b", re.I)),
    ("a private address", re.compile(r"\b(?:10\.\d{1,3}|192\.168|172\.(?:1[6-9]|2\d|3[01]))\.\d{1,3}\.\d{1,3}\b")),
]
LONG_TOKEN_RE = re.compile(r"(?<![A-Za-z0-9])[A-Za-z0-9]{24,}(?![A-Za-z0-9])")
URL_RE = re.compile(r"https?://[^\s)>\]]+")


@dataclass(frozen=True)
class Finding:
    file: str
    line: int
    check: str
    message: str

    def format(self) -> str:
        return f"{self.file}:{self.line}: [{self.check}] {self.message}"


@dataclass
class Block:
    kind: str  # heading, para, item, table
    start: int  # 0-based line index
    end: int  # exclusive
    text: str  # with code blanked
    stack: tuple[str, ...]  # headings enclosing it, outermost first


@dataclass
class Doc:
    rel: str
    path: Path
    lines: list[str]
    plain: list[str]  # code fences and code spans blanked
    headings: list[tuple[int, int, str]] = field(default_factory=list)  # (line, level, text)
    stacks: list[tuple[str, ...]] = field(default_factory=list)  # per line: enclosing headings
    blocks: list[Block] = field(default_factory=list)

    @property
    def is_topic(self) -> bool:
        return self.rel not in SPECIAL

    def slugs(self) -> set[str]:
        seen: dict[str, int] = {}
        out = set()
        for _, _, text in self.headings:
            s = slug(text)
            n = seen.get(s, 0)
            out.add(s if n == 0 else f"{s}-{n}")
            seen[s] = n + 1
        return out

    def in_rules_section(self, stack: tuple[str, ...]) -> bool:
        return "## Rules" in stack


@dataclass
class Guide:
    root: Path
    bundle: bool
    repo: Path | None
    datasheets: Path
    docs: dict[str, Doc]
    deny: list[str]


# ── parsing ──────────────────────────────────────────────────────────────


def slug(text: str) -> str:
    """GitHub's heading anchor: markup dropped, lower case, punctuation removed, spaces to hyphens."""
    t = re.sub(r"`([^`]*)`", r"\1", text)
    t = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", t)
    t = t.strip().lower()
    t = "".join(ch for ch in t if ch.isalnum() or ch in "-_ ")
    return t.replace(" ", "-")


def blank_code_spans(line: str) -> str:
    return CODE_SPAN_RE.sub(lambda m: " " * len(m.group(0)), line)


def parse(root: Path, path: Path) -> Doc:
    rel = path.relative_to(root).as_posix()
    lines = path.read_text(encoding="utf-8").splitlines()
    plain: list[str] = []
    in_fence = False
    for line in lines:
        if FENCE_RE.match(line):
            in_fence = not in_fence
            plain.append("")
            continue
        plain.append("" if in_fence else blank_code_spans(line))
    doc = Doc(rel, path, lines, plain)

    stack: list[tuple[int, str]] = []
    in_fence = False
    for i, line in enumerate(lines):
        if FENCE_RE.match(line):
            in_fence = not in_fence
        m = None if in_fence else HEADING_RE.match(line)
        if m:
            level = len(m.group(1))
            doc.headings.append((i, level, m.group(2)))
            while stack and stack[-1][0] >= level:
                stack.pop()
            stack.append((level, f"{m.group(1)} {m.group(2)}"))
        doc.stacks.append(tuple(s for _, s in stack))

    doc.blocks = split_blocks(doc)
    return doc


def split_blocks(doc: Doc) -> list[Block]:
    blocks: list[Block] = []
    cur: list | None = None  # [kind, start, end]
    blank = False

    def close():
        nonlocal cur
        if cur:
            kind, start, end = cur
            text = "\n".join(doc.plain[start:end])
            blocks.append(Block(kind, start, end, text, doc.stacks[start]))
        cur = None

    in_fence = False
    for i, line in enumerate(doc.lines):
        if FENCE_RE.match(line):
            close()
            in_fence = not in_fence
            blank = False
            continue
        if in_fence:
            continue
        if not line.strip():
            if not (cur and cur[0] == "item"):
                close()
            blank = True
            continue
        indented = line[:1] in (" ", "\t")
        if HEADING_RE.match(line):
            close()
            blocks.append(Block("heading", i, i + 1, doc.plain[i], doc.stacks[i]))
        elif line.lstrip().startswith("|") and not indented:
            if not (cur and cur[0] == "table" and not blank):
                close()
                cur = ["table", i, i]
        elif ITEM_RE.match(line):
            close()
            cur = ["item", i, i]
        elif indented and cur and cur[0] == "item":
            pass
        elif cur and cur[0] == "para" and not blank:
            pass
        else:
            close()
            cur = ["para", i, i]
        if cur:
            cur[2] = i + 1
        blank = False
    close()
    return blocks


def tag_parts(text: str):
    """Yield (offset, part) for every bracketed tag or citation part in text (link definitions aside)."""
    for m in BRACKET_RE.finditer(text):
        if LINK_DEF_RE.match(text, text.rfind("\n", 0, m.start()) + 1) and text[m.end() : m.end() + 1] == ":":
            continue
        offset = m.start()
        for part in m.group(1).split(";"):
            yield offset, part.strip()


def classify(part: str) -> tuple[str, str | None]:
    """('inference'|'measured'|'decided'|'cite'|'bare'|'bad'|'none', detail). 'bare' is a key without a page."""
    if part == "inference":
        return "inference", None
    m = re.match(r"^(measured|decided):\s*(.*)$", part)
    if m:
        kind, rest = m.groups()
        if kind == "measured" and not re.match(r"^[^,]+,.*\d{4}-\d{2}-\d{2}", rest):
            return "bad", f"a measured tag needs where and a date: [measured: rev 2, YYYY-MM-DD], not [{part}]"
        if kind == "decided" and not re.match(r"^(owner|design)\b", rest):
            return "bad", f"a decided tag says owner or design: [decided: owner], not [{part}]"
        return kind, rest
    if re.match(r"^[a-z]+:", part) or (part.startswith("infer") and part != "inference"):
        return "bad", f"unknown tag [{part}]; the tags are a source key, measured:, decided: and inference"
    first, _, locator = part.partition(" ")
    if KEY_RE.match(first):
        return ("cite" if locator.strip() else "bare"), first
    return "none", None


def is_tag(part: str) -> bool:
    return classify(part)[0] in ("inference", "measured", "decided", "cite", "bare")


def has_tag(text: str) -> bool:
    return any(is_tag(p) for _, p in tag_parts(text))


def line_of(block: Block, offset: int) -> int:
    return block.start + block.text.count("\n", 0, offset) + 1


# ── the checks ───────────────────────────────────────────────────────────


def check_lines(g: Guide) -> list[Finding]:
    out = []
    for doc in g.docs.values():
        limit = INDEX_LIMIT if doc.rel == INDEX else FILE_LIMIT
        if len(doc.lines) > limit:
            out.append(Finding(doc.rel, limit + 1, "lines", f"{len(doc.lines)} lines; the limit is {limit}"))
    return out


def check_shape(g: Guide) -> list[Finding]:
    out = []
    for doc in g.docs.values():
        seen: dict[str, int] = {}
        for line, level, text in doc.headings:
            key = f"{level}:{slug(text)}"
            if key in seen:
                out.append(Finding(doc.rel, line + 1, "shape", f"heading repeats line {seen[key] + 1}: {text}"))
            seen.setdefault(key, line)
        if not doc.is_topic:
            continue
        lines = doc.lines
        if not lines or not lines[0].startswith("# "):
            out.append(Finding(doc.rel, 1, "shape", "a topic file starts with its '# ' title"))
            continue
        i = 1
        while i < len(lines) and not lines[i].strip():
            i += 1
        start = i
        while i < len(lines) and lines[i].strip() and not lines[i].startswith("#"):
            i += 1
        summary = i - start
        if summary == 0:
            out.append(Finding(doc.rel, start + 1, "shape", "a summary follows the title"))
        elif summary > SUMMARY_LIMIT:
            out.append(Finding(doc.rel, start + 1, "shape", f"the summary is {summary} lines; at most {SUMMARY_LIMIT}"))
        first_h2 = next(((ln, t) for ln, lv, t in doc.headings if lv == 2), None)
        if first_h2 is None or first_h2[1] != "Rules":
            out.append(Finding(doc.rel, (first_h2[0] + 1) if first_h2 else 1, "shape", "the first section is '## Rules'"))
        else:
            between = [ln for ln in range(i, first_h2[0]) if lines[ln].strip()]
            if between:
                out.append(Finding(doc.rel, between[0] + 1, "shape", "only the summary comes before '## Rules'"))
    index = g.docs.get(INDEX)
    if index is None:
        out.append(Finding(INDEX, 1, "shape", "the guide has no index"))
    else:
        linked = set()
        for line in index.plain:
            for m in LINK_RE.finditer(line):
                target = m.group(2).split("#")[0]
                if target and not target.startswith(("http:", "https:", "mailto:")):
                    linked.add((index.path.parent / target).resolve())
        for doc in g.docs.values():
            if doc.rel != INDEX and doc.path.resolve() not in linked:
                out.append(Finding(INDEX, 1, "shape", f"the index doesn't link to {doc.rel}"))
    return out


def check_links(g: Guide) -> list[Finding]:
    out = []
    root = g.root.resolve()
    for doc in g.docs.values():
        for n, line in enumerate(doc.plain, 1):
            for m in LINK_RE.finditer(line):
                target = m.group(2)
                if target.startswith(("http:", "https:", "mailto:")):
                    continue
                path_part, _, anchor = target.partition("#")
                dest = (doc.path.parent / path_part).resolve() if path_part else doc.path.resolve()
                if root not in dest.parents and dest != root:
                    out.append(Finding(doc.rel, n, "links", f"{target} leaves the guide"))
                    continue
                if not dest.exists():
                    out.append(Finding(doc.rel, n, "links", f"{target}: no such file"))
                    continue
                if anchor:
                    rel = dest.relative_to(root).as_posix()
                    other = g.docs.get(rel)
                    if other is None or anchor not in other.slugs():
                        out.append(Finding(doc.rel, n, "links", f"{target}: no heading with that anchor"))
    return out


def source_entries(g: Guide) -> dict[str, dict]:
    """Key -> {line, bundled, url} from sources.md's '### KEY' sections."""
    doc = g.docs.get(SOURCES)
    entries: dict[str, dict] = {}
    if doc is None:
        return entries
    current = None
    for n, line in enumerate(doc.lines, 1):
        m = re.match(r"^###\s+(\S+)\s*$", line)
        if m:
            current = m.group(1)
            entries[current] = {"line": n, "bundled": None, "url": None}
            continue
        if current is None:
            continue
        m = re.match(r"^\s*-\s+\*\*Bundled at:\*\*\s+`([^`]+)`", line)
        if m:
            entries[current]["bundled"] = m.group(1)
        m = re.match(r"^\s*-\s+\*\*Retrieved from:\*\*\s+<?(https?://[^\s>]+)>?", line)
        if m:
            entries[current]["url"] = m.group(1)
    return entries


def datasheet_path(g: Guide, bundled: str) -> Path:
    return g.datasheets / bundled.removeprefix("datasheets/")


def check_keys(g: Guide) -> list[Finding]:
    out = []
    entries = source_entries(g)
    if SOURCES not in g.docs:
        out.append(Finding(SOURCES, 1, "keys", "the guide has no sources file"))
    for key, e in entries.items():
        if not KEY_RE.match(key):
            out.append(Finding(SOURCES, e["line"], "keys", f"{key} isn't a key: capitals and digits, with a hyphen"))
        if not e["url"]:
            out.append(Finding(SOURCES, e["line"], "keys", f"{key} has no '**Retrieved from:** <url>'"))
        if not e["bundled"] or not e["bundled"].startswith("datasheets/"):
            out.append(Finding(SOURCES, e["line"], "keys", f"{key} has no '**Bundled at:** `datasheets/...`'"))
        elif not datasheet_path(g, e["bundled"]).is_file():
            out.append(
                Finding(SOURCES, e["line"], "keys", f"{key}: {e['bundled']} isn't on disk; fetch it from {e['url']}")
            )
    cited: set[str] = set()
    for doc in g.docs.values():
        if doc.rel == SOURCES:
            continue
        for block in doc.blocks:
            for offset, part in tag_parts(block.text):
                kind, key = classify(part)
                if kind not in ("cite", "bare"):
                    continue
                cited.add(key)
                n = line_of(block, offset)
                if key not in entries:
                    out.append(Finding(doc.rel, n, "keys", f"undefined source key {key}"))
                if kind == "bare":
                    out.append(Finding(doc.rel, n, "keys", f"[{key}] needs a page, table or section after the key"))
    for key, e in entries.items():
        if key not in cited:
            out.append(Finding(SOURCES, e["line"], "keys", f"{key} is cited nowhere; remove it"))
    return out


def check_tags(g: Guide) -> list[Finding]:
    out = []
    for doc in g.docs.values():
        if doc.rel == SOURCES:
            continue
        for block in doc.blocks:
            for offset, part in tag_parts(block.text):
                kind, detail = classify(part)
                n = line_of(block, offset)
                if kind == "bad":
                    out.append(Finding(doc.rel, n, "tags", detail))
                elif kind == "inference":
                    allowed = doc.rel in INFERENCE_FILES or any(
                        h.rstrip().lower().endswith("(inference)") for h in doc.stacks[n - 1]
                    )
                    if not allowed:
                        out.append(
                            Finding(doc.rel, n, "tags", "[inference] outside a section whose heading ends '(inference)'")
                        )
        if doc.is_topic:
            out += coverage(doc)
    return out


def coverage(doc: Doc) -> list[Finding]:
    """Every paragraph, list item and table in a topic file carries a tag (design D3)."""
    out = []
    summary = next((b for b in doc.blocks if b.kind == "para"), None)
    cover = False  # a tagged lead-in ending ':' covers the list items after it
    after_tagged_para = False
    for b in doc.blocks:
        if b.kind == "heading":
            cover = after_tagged_para = False
            continue
        if b is summary or doc.in_rules_section(b.stack):
            continue
        tagged = has_tag(b.text)
        if b.kind == "para":
            stripped = b.text.strip()
            if stripped.startswith(("See ", "<!--")):
                cover = after_tagged_para = False
                continue
            lead_in = stripped.endswith(":")
            if not tagged and not lead_in:
                out.append(Finding(doc.rel, b.start + 1, "tags", "a paragraph without a tag"))
            cover = tagged and lead_in
            after_tagged_para = tagged
            continue
        if b.kind == "item":
            ok = tagged or cover
        else:  # a table: tagged itself, or straight after a tagged paragraph
            ok = tagged or after_tagged_para
            cover = False
        after_tagged_para = False
        if not ok:
            what = "list item" if b.kind == "item" else "table"
            out.append(Finding(doc.rel, b.start + 1, "tags", f"a {what} without a tag"))
    return out


def check_rules(g: Guide) -> list[Finding]:
    out = []
    rules_doc = g.docs.get(RULES)
    defined: dict[str, int] = {}
    if rules_doc is None:
        return [Finding(RULES, 1, "rules", "the guide has no rules file")]
    for b in rules_doc.blocks:
        if b.kind != "item":
            continue
        ids = RULE_ID_RE.findall(b.text)
        if not ids:
            out.append(Finding(RULES, b.start + 1, "rules", "a rule without an ID like **VDP-1.**"))
            continue
        rid = ids[0]
        if rid in defined:
            out.append(Finding(RULES, b.start + 1, "rules", f"{rid} is defined twice"))
        defined.setdefault(rid, b.start + 1)
        if not has_tag(b.text):
            out.append(Finding(RULES, b.start + 1, "rules", f"{rid} has no tag"))
        if not any(".md#" in m.group(2) for m in LINK_RE.finditer(b.text)):
            out.append(Finding(RULES, b.start + 1, "rules", f"{rid} doesn't link to the section that explains it"))
    listed: set[str] = set()
    for doc in g.docs.values():
        if not doc.is_topic:
            continue
        for b in doc.blocks:
            if b.kind == "heading" or not doc.in_rules_section(b.stack):
                continue
            for rid in RULE_ID_RE.findall(b.text):
                listed.add(rid)
                if rid not in defined:
                    out.append(Finding(doc.rel, b.start + 1, "rules", f"{rid} isn't in rules.md"))
    for rid, n in defined.items():
        if rid not in listed:
            out.append(Finding(RULES, n, "rules", f"{rid} isn't listed in any topic file's Rules section"))
    return out


def reference_exists(g: Guide, path: str) -> bool:
    if g.bundle:
        return (g.root / path).exists()
    name, _, rest = path.removeprefix("reference/").partition("/")
    if name not in REFERENCE_MAP or g.repo is None:
        return False
    return (g.repo / REFERENCE_MAP[name] / rest).exists()


def check_paths(g: Guide) -> list[Finding]:
    out = []
    for doc in g.docs.values():
        for n, line in enumerate(doc.lines, 1):
            for m in REPO_PATH_RE.finditer(line):
                if line[m.start() :].startswith(INSTALL_PATH):
                    continue
                out.append(Finding(doc.rel, n, "paths", f"{m.group(0)} is a path into this repo, not the bundle"))
            if doc.rel == SOURCES:
                continue
            for m in BUNDLE_CODE_RE.finditer(line):
                path = m.group(1).rstrip("/")
                if path in ("reference", "datasheets"):
                    continue  # the bundle's folders themselves
                if path.startswith("reference/"):
                    ok = reference_exists(g, path)
                else:
                    ok = datasheet_path(g, path).exists()
                if not ok:
                    out.append(Finding(doc.rel, n, "paths", f"{path} doesn't exist"))
    return out


def scan_leaks(rel: str, lines: list[str], deny_terms: list[str]) -> list[Finding]:
    """Leak findings for one file's lines. pack.py runs this over the reference code too."""
    out = []
    deny = [(t, re.compile(r"(?<![A-Za-z0-9])" + re.escape(t) + r"(?![A-Za-z0-9])", re.I)) for t in deny_terms]
    for n, line in enumerate(lines, 1):
        for what, rx in LEAK_PATTERNS:
            if rx.search(line):
                out.append(Finding(rel, n, "leaks", f"looks like {what}"))
        urls = [m.span() for m in URL_RE.finditer(line)]
        for m in LONG_TOKEN_RE.finditer(line):
            tok = m.group(0)
            inside_url = any(a <= m.start() < b for a, b in urls)
            mixed = re.search(r"[A-Z]", tok) and re.search(r"[a-z]", tok) and re.search(r"\d", tok)
            if mixed and not inside_url:
                out.append(Finding(rel, n, "leaks", "looks like a secret token"))
        for term, rx in deny:
            if rx.search(line):
                out.append(Finding(rel, n, "leaks", f"one of the owner's identifiers ({term[:1]}…)"))
    return out


def check_leaks(g: Guide) -> list[Finding]:
    out = []
    for doc in g.docs.values():
        out += scan_leaks(doc.rel, doc.lines, g.deny)
    return out


CHECKS = {
    "lines": check_lines,
    "shape": check_shape,
    "links": check_links,
    "keys": check_keys,
    "tags": check_tags,
    "rules": check_rules,
    "paths": check_paths,
    "leaks": check_leaks,
}


# ── running ──────────────────────────────────────────────────────────────


def machine_deny_terms(root: Path) -> list[str]:
    """The owner's identifiers, read from this machine at run time, never stored in the guide."""
    terms: set[str] = set()

    def git(key: str) -> str:
        try:
            r = subprocess.run(["git", "config", "--get", key], cwd=root, capture_output=True, text=True, timeout=10)
            return r.stdout.strip()
        except (OSError, subprocess.SubprocessError):
            return ""

    email = git("user.email")
    if email:
        terms.update({email, email.split("@")[0]})
    name = git("user.name")
    if name:
        terms.add(name)
        terms.update(w for w in name.split() if len(w) >= 4)
    for var in ("USER", "LOGNAME"):
        if len(os.environ.get(var, "")) >= 3:
            terms.add(os.environ[var])
    host = socket.gethostname().split(".")[0]
    if len(host) >= 4 and host.lower() != "localhost":
        terms.add(host)
    deny = root / "tools" / "deny.txt"
    if deny.is_file():
        for line in deny.read_text(encoding="utf-8").splitlines():
            if line.strip() and not line.lstrip().startswith("#"):
                terms.add(line.strip())
    return sorted(terms)


def load(root: Path, deny_terms: list[str] | None = None) -> Guide:
    root = root.resolve()
    bundle = (root / "STAMP").is_file()
    repo = None if bundle else root.parents[1]
    datasheets = root / "datasheets" if bundle else root.parents[0] / "datasheets"
    docs: dict[str, Doc] = {}
    for path in sorted(root.rglob("*.md")):
        rel = path.relative_to(root)
        if rel.parts[0] in SKIP_DIRS:
            continue
        doc = parse(root, path)
        docs[doc.rel] = doc
    deny = machine_deny_terms(root) if deny_terms is None else deny_terms
    return Guide(root, bundle, repo, datasheets, docs, deny)


def check_guide(root: Path, deny_terms: list[str] | None = None, checks=None) -> list[Finding]:
    g = load(root, deny_terms)
    findings: list[Finding] = []
    for name, fn in (checks or CHECKS).items():
        findings += fn(g)
    return sorted(set(findings), key=lambda f: (f.file, f.line, f.check, f.message))


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="Check the VDP and UART development guide.")
    ap.add_argument("guide", nargs="?", type=Path, default=Path(__file__).resolve().parents[1])
    args = ap.parse_args(argv)
    findings = check_guide(args.guide)
    for f in findings:
        print(f.format())
    n = len(load(args.guide, []).docs)
    print(f"{n} files, {len(findings)} findings" if findings else f"{n} files, all checks pass")
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
