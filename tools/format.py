#!/usr/bin/env python3
"""Format the C sources: every .c and .h under src/ and include/.

    tools/format.py                 format the whole tree in place
    tools/format.py PATH...         format these files (or directories) only
    tools/format.py --check [PATH]  change nothing; list unformatted files, exit 1 if any
    tools/format.py --stdout FILE   print the formatted file instead of writing it

The output depends only on the tokens, not on how the input was laid out. A pre-pass joins all
code onto one line, and each #define body onto its #define line, keeping only what cannot be
derived from the tokens: comments, whether a comment starts or ends its line, whether a blank line
follows a comment on its own line, the other preprocessor lines, the blank lines between two
comments or preprocessor lines (at most one), the text under #if 0, and the text between
/* clang-format off */ and /* clang-format on */ (which stays as written; keep it for tables
whose layout carries meaning). It puts in the other blank lines by fixed rules:

- one blank line around each function and struct/union/enum definition, and around a variable
  whose brace initializer takes more than one line (found by a second round);
- one blank line between other top-level declarations of different kinds (prototypes, extern
  variables, other variables, typedefs), none inside a run of one kind;
- one blank line between top-level code and a preprocessor line, except just inside an
  #if/#else/#endif group;
- one blank line after the declarations at the top of a block when statements follow;
- no other blank lines in code. A comment on its own line goes with the code after it.

clang-format (exactly CLANG_FORMAT_VERSION, config in .clang-format) then lays the code out. Only
whitespace changes, except that clang-format adds braces around single-statement bodies (not in
the NO_INSERT_BRACES files).

uncrustify (config in .uncrustify.cfg) then runs on clang-format's output to add blank lines
clang-format has no option for: after each finished if/for/while/switch/do statement and before a
return that is not first in its block. Only those blank lines are taken from uncrustify's output;
the rest of the layout stays clang-format's.

Shadow Tower copy of verdite-project/sta-decomp's tools/format.py, .clang-format and
.uncrustify.cfg. Differences: the uncrustify pass is on by default (STA's tree is formatted with
its --uncrustify; --no-uncrustify or FORMAT_UNCRUSTIFY=0 turns it off), the retail claims of
include/kf/lib/address.h are kept on their own lines (CLAIMS; StatementMacros in .clang-format),
and the NO_INSERT_BRACES files keep their brace-less bodies.
"""

import argparse
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys

CLANG_FORMAT_VERSION = "21.1.8"
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CONFIG = os.path.join(ROOT, ".clang-format")
UNCRUSTIFY_CONFIG = os.path.join(ROOT, ".uncrustify.cfg")
DEFAULT_DIRS = ("src", "include")
# Shadow Tower: files whose single-statement bodies stay without braces. GCC 2.7.2 gives a
# brace-enclosed statement its own binding level, and in effect_update (ST.EXE and its VS.EXE
# copy) each one shrinks the stack frame (all of them: 400 -> 328 bytes); retail's frame needs
# the bodies as they are.
NO_INSERT_BRACES = {"src/game/effect/effect_update.c", "src/versus/effect/effect_update.c"}

# ---------------------------------------------------------------------------------------------
# Tokens

PUNCT = sorted(
    """... <<= >>= -> ++ -- << >> <= >= == != && || *= /= %= += -= &= ^= |= ##
    { } ( ) [ ] ; , . < > + - * / % & | ^ ! ~ ? : = #""".split(),
    key=len,
    reverse=True,
)
TOKEN_RE = re.compile(
    r"""
    (?P<ws>[ \t\f\v\n]+)
  | (?P<comment>/\*.*?\*/|//[^\n]*)
  | (?P<string>(?:L|u8|u|U)?"(?:\\.|[^"\\\n])*")
  | (?P<char>(?:L|u|U)?'(?:\\.|[^'\\\n])*')
  | (?P<number>\.?[0-9](?:[eEpP][+-]|[0-9A-Za-z_.])*)
  | (?P<ident>[A-Za-z_$][A-Za-z0-9_$]*)
  | (?P<punct>"""
    + "|".join(re.escape(p) for p in PUNCT)
    + r""")
    """,
    re.X | re.S,
)
DIRECTIVE_RE = re.compile(r"[ \t\f\v]*#")
IF0_RE = re.compile(r"#\s*if\s+0\b")
FMT_OFF_RE = re.compile(r"(/\*|//)\s*clang-format off\b")
FMT_ON_RE = re.compile(r"(/\*|//)\s*clang-format on\b")
# a bit-field width that clang-format moved to a line of its own: "        : 1; /* ... */"
BITFIELD_WIDTH_RE = re.compile(r"\s*:\s*\w+\s*;")


class Tok:
    __slots__ = ("kind", "text", "ws")

    def __init__(self, kind, text, ws):
        self.kind = kind  # 'code', 'comment' or 'pp'
        self.text = text
        self.ws = ws  # the whitespace before the token in the input

    def __repr__(self):
        return f"Tok({self.kind}, {self.text!r})"


def _directive_end(src, pos):
    """End of the preprocessor line starting at pos (its final newline not included)."""
    n = len(src)
    while pos < n:
        c = src[pos]
        if c == "\n":
            return pos
        if src.startswith("\\\n", pos):
            pos += 2
        elif src.startswith("/*", pos):
            end = src.find("*/", pos + 2)
            if end < 0:
                raise ValueError("unterminated comment")
            pos = end + 2
        elif src.startswith("//", pos):
            end = src.find("\n", pos)
            return n if end < 0 else end
        elif c in "\"'":
            m = TOKEN_RE.match(src, pos)
            pos = m.end() if m and m.lastgroup in ("string", "char") else pos + 1
        else:
            pos += 1
    return n


def _if0_end(src, pos):
    """End of the text an #if 0 at pos's line disables: up to its matching #else, #elif or
    #endif line (not included). clang-format leaves that text alone, so it stays as it is."""
    level = 0
    n = len(src)
    while pos < n:
        pos += 1  # past the newline
        m = DIRECTIVE_RE.match(src, pos)
        end = _directive_end(src, pos) if m else src.find("\n", pos)
        end = n if end < 0 else end
        if m:
            name = _pp_name(src[m.end() - 1 : end])
            if name in ("if", "ifdef", "ifndef"):
                level += 1
            elif name in ("else", "elif", "endif") and level == 0:
                return pos - 1
            elif name == "endif":
                level -= 1
        pos = end
    raise ValueError("#if 0 without #endif")


def tokenize(src):
    """Split src into code tokens, comments and preprocessor lines. Returns (tokens, tail ws)."""
    toks = []
    pos, n = 0, len(src)
    ws = ""
    line_start = True
    while pos < n:
        if line_start:
            m = DIRECTIVE_RE.match(src, pos)
            if m:
                end = _directive_end(src, pos)
                if IF0_RE.match(src, m.end() - 1):
                    end = _if0_end(src, end)
                toks.append(Tok("pp", src[m.end() - 1 : end].rstrip(), ws + src[pos : m.end() - 1]))
                ws = ""
                pos = end
                line_start = False
                continue
        m = TOKEN_RE.match(src, pos)
        if not m:
            line = src.count("\n", 0, pos) + 1
            raise ValueError(f"line {line}: cannot tokenize {src[pos:pos + 20]!r}")
        pos = m.end()
        if m.lastgroup == "ws":
            ws += m.group()
            line_start = line_start or "\n" in m.group()
            continue
        line_start = False
        if m.lastgroup == "comment" and FMT_OFF_RE.match(m.group()):
            # verbatim up to the end of the next "clang-format on" comment, like a directive
            on = FMT_ON_RE.search(src, pos)
            if not on:
                raise ValueError("clang-format off without clang-format on")
            end = TOKEN_RE.match(src, on.start()).end()
            toks.append(Tok("pp", src[m.start() : end], ws))
            pos = end
        else:
            toks.append(Tok("comment" if m.lastgroup == "comment" else "code", m.group(), ws))
        ws = ""
    return toks, ws


# ---------------------------------------------------------------------------------------------
# Blank-line rules

DECL_START = set(
    """typedef extern static auto register const volatile signed unsigned char short int long
    float double void struct union enum inline __inline __inline__ _Bool __attribute__
    __attribute __extension__""".split()
)
STMT_KEYWORDS = set(
    """return goto if else while do for switch case default break continue sizeof asm __asm
    __asm__""".split()
)
# after the first parenthesis group of a top-level item: these do not start K&R parameter
# declarations
NOT_KNR = set(";{,=([".split()) | {"__attribute__", "__attribute", "asm", "__asm", "__asm__"}
CONTROL = ("if", "while", "for", "switch")
# Shadow Tower: the retail claims of include/kf/lib/address.h, which expand to nothing. Each
# stands on its own line (StatementMacros in .clang-format). A function or data claim goes with
# the definition after it as one top-level item; a range claim (a whole object's constants,
# switch tables or small data) is an item of its own.
ITEM_CLAIMS = {"ADDRESS", "ADDRESS_AT", "DATA", "DATA_AT"}
RANGE_CLAIMS = {"RODATA", "RODATA_AT", "JUMPTABLES", "JUMPTABLES_AT", "SDATA", "SDATA_AT"}
CLAIMS = ITEM_CLAIMS | RANGE_CLAIMS
PP_OPEN = ("if", "ifdef", "ifndef", "else", "elif")
PP_CLOSE = ("else", "elif", "endif")


def _pp_name(text):
    m = re.match(r"#\s*([A-Za-z_]+)", text)
    return m.group(1) if m else ""


def _is_ident(t):
    return t is not None and re.match(r"[A-Za-z_$]", t) is not None and t not in STMT_KEYWORDS


def _is_declaration(ts):
    """Whether a statement starting with the code tokens ts is a declaration."""
    t = list(ts) + [None] * 8
    if t[0] in DECL_START:
        return True
    if not _is_ident(t[0]):
        return False
    if _is_ident(t[1]):  # T x
        return True
    i = 1
    while t[i] == "*":
        i += 1
    if i > 1:  # T *x; T *const x = ...
        while t[i] in ("const", "volatile"):
            i += 1
        return _is_ident(t[i]) and t[i + 1] in (";", "=", ",", "[", ")")
    # T (*x)(...); T (*x)[...]
    return t[1] == "(" and t[2] == "*" and _is_ident(t[3]) and t[4] == ")" and t[5] in ("(", "[")


def _strip_claims(ts):
    """ts without the claims it starts with."""
    i = 0
    while i + 1 < len(ts) and ts[i] in CLAIMS and ts[i + 1] == "(":
        depth = 0
        for j in range(i + 1, len(ts)):
            if ts[j] == "(":
                depth += 1
            elif ts[j] == ")":
                depth -= 1
                if depth == 0:
                    break
        i = j + 1
    return ts[i:]


def _item_kind(ts):
    """Kind of a brace-less top-level item, from its code tokens."""
    ts = _strip_claims(ts)
    if not ts:
        return "claim"
    if ts[0] == "typedef":
        return "typedef"
    depth = 0
    call = assign = False
    for i, t in enumerate(ts):
        if t in ("(", "["):
            if t == "(" and depth == 0 and i and _is_ident(ts[i - 1]):
                call = True
            depth += 1
        elif t in (")", "]"):
            depth -= 1
        elif t == "=" and depth == 0:
            assign = True
    if call and not assign:
        return "proto"
    return "extern" if ts[0] == "extern" else "var"


def blank_rules(toks, tall=()):
    """Return (blank, depth, items). blank[i]: whether a blank line goes before code token i;
    depth[i]: the brace depth at token i; items: the top-level items as [first token, last token,
    tokens, has a function or struct body, has an initializer in braces]. tall: the ordinals of
    the items with a brace initializer that take more than one line; they are set off by blank
    lines like a function."""
    n = len(toks)
    code = [i for i in range(n) if toks[i].kind == "code"]
    text = [toks[i].text for i in code]
    blank = [False] * n
    depth = [0] * n

    stack = []  # per open brace: [kind, block state]; kinds: func block record init
    paren = 0
    record_paren = None  # paren depth of a struct/union/enum keyword waiting for its body
    attr_paren = None  # paren depth of an __attribute__ whose parentheses are being skipped
    attr_next = False
    openers = []  # the token before each open parenthesis
    closed_opener = None  # the token before the parenthesis the last ")" closed
    items = []
    cur = None
    first_paren_done = after_paren = knr = assign = False
    claims_only = False  # whether the current item has only claims so far
    claim_next = None  # a claim whose parenthesis comes next
    claim_paren = None  # paren depth of the claim whose parentheses are being skipped
    claim_name = None
    prev = None

    for idx, i in enumerate(code):
        t = text[idx]
        depth[i] = len(stack)

        if not stack and paren == 0:
            if cur is None:
                cur = [i, i, [], False, False]
                items.append(cur)
                first_paren_done = after_paren = knr = assign = False
                claims_only = True
            if claims_only and t in CLAIMS and text[idx + 1 : idx + 2] == ["("]:
                claim_next = t
            elif not (t == "(" and claim_next):
                claims_only = False
            if after_paren and t != ")":
                after_paren = False
                knr = not assign and t not in NOT_KNR and (_is_ident(t) or t in DECL_START)

        # declarations at the top of a compound statement
        if stack and paren == 0 and stack[-1][1] is not None:
            st = stack[-1][1]
            if st["at_start"] and t != "}":
                st["at_start"] = False
                if st["decls"]:
                    if _is_declaration(text[idx : idx + 16]):
                        st["seen"] = True
                    else:
                        st["decls"] = False
                        blank[i] = st["seen"]

        if cur is not None:
            cur[1] = i
            cur[2].append(t)

        if t in ("struct", "union", "enum"):
            record_paren = paren
        elif t in ("__attribute__", "__attribute"):
            attr_next = True
        elif t == "(":
            if claim_next:
                claim_paren, claim_name, claim_next = paren, claim_next, None
            elif attr_next:
                attr_paren = paren
                attr_next = False
            elif record_paren is not None and attr_paren is None and _is_ident(prev):
                record_paren = None  # struct S f(...)
            openers.append(prev)
            paren += 1
        elif t == ")":
            paren -= 1
            closed_opener = openers.pop() if openers else None
            closes_attr = attr_paren is not None and paren <= attr_paren
            if closes_attr:
                attr_paren = None
            if record_paren is not None and paren < record_paren:
                record_paren = None  # (struct S *)
            closes_claim = claim_paren is not None and paren == claim_paren
            if closes_claim:
                claim_paren = None
                if claim_name in RANGE_CLAIMS and not stack and paren == 0:
                    cur = None  # a range claim is an item of its own
            # an __attribute__((...)) or a claim is not the parameter list K&R declarations follow
            elif not stack and paren == 0 and not first_paren_done and not closes_attr:
                first_paren_done = after_paren = True
        elif t == "{":
            if stack and stack[-1][0] == "init":
                kind = "init"
            elif record_paren is not None:
                kind = "record"
            elif prev in ("=", ",", "("):
                kind = "init"
            elif not stack:
                kind = "func" if prev == ")" or knr else "init"
            elif prev == ")" and not (_is_ident(closed_opener) or closed_opener in CONTROL):
                kind = "init"  # (T){...}
            elif stack[-1][0] == "record":
                kind = "record"
            else:
                kind = "block"
            record_paren = None
            if not stack and cur is not None:
                cur[3 if kind in ("func", "record") else 4] = True
            state = None
            if kind in ("func", "block"):
                state = {"at_start": True, "decls": True, "seen": False}
            stack.append([kind, state])
        elif t == "}":
            if stack:
                kind = stack.pop()[0]
                if not stack and kind == "func":
                    cur = None
                elif kind in ("func", "block") and stack and stack[-1][1] is not None:
                    stack[-1][1]["at_start"] = paren == 0
        elif t == ";":
            record_paren = None
            if stack and paren == 0 and stack[-1][1] is not None:
                stack[-1][1]["at_start"] = True
            if not stack and paren == 0 and not knr:
                cur = None
        elif t == "=" and attr_paren is None:
            record_paren = None
            if not stack and paren == 0:
                assign = True
        prev = t

    prevk = None
    for n_item, (start, _, ts, body, init) in enumerate(items):
        k = "body" if body or (init and n_item in tall) else _item_kind(ts)
        if prevk is not None:
            blank[start] = k == "body" or prevk == "body" or k != prevk
        prevk = k
    return blank, depth, items


# ---------------------------------------------------------------------------------------------
# Pre-pass: the canonical layout clang-format starts from


def _nl(ws):
    return "\n" in ws


def _keep(ws):
    """Separator between two comments or preprocessor lines: as in the input, one blank at most."""
    if ws.count("\n") >= 2:
        return "\n\n"
    return "\n" if "\n" in ws else " "


def tall_items(src):
    """Ordinals of the top-level items with a brace initializer that span more than one line."""
    toks, _ = tokenize(src)
    line = []
    n = 0
    for t in toks:
        n += t.ws.count("\n")
        line.append(n)
        n += t.text.count("\n")
    _, _, items = blank_rules(toks)
    return {k for k, it in enumerate(items) if it[4] and line[it[0]] != line[it[1]]}


DEFINE_RE = re.compile(r"#\s*define\s+[A-Za-z_][A-Za-z0-9_]*(\([^)]*\))?")


def _join_define(text):
    """A #define with its body on one line, one space between tokens (clang-format keeps some of
    a macro body's line breaks). A body with a // comment stays as it is."""
    m = DEFINE_RE.match(text)
    if not m:
        return text
    out = [m.group()]
    pos = m.end()
    while pos < len(text):
        while pos < len(text) and (text[pos] in " \t\f\v" or text.startswith("\\\n", pos)):
            pos += 2 if text[pos] == "\\" else 1
        if pos >= len(text):
            break
        tm = TOKEN_RE.match(text, pos)
        if tm is None or tm.lastgroup == "ws" or tm.group().startswith("//"):
            return text
        out += [" ", tm.group()]
        pos = tm.end()
    return "".join(out)


def prepass(src, tall=()):
    toks, tail = tokenize(src)
    for t in toks:
        if t.kind == "pp":
            t.text = _join_define(t.text)
    blank, depth, _ = blank_rules(toks, tall)
    n = len(toks)
    out = []
    prev = None  # index of the previous code token
    i = 0
    while True:
        j = i
        while j < n and toks[j].kind != "code":
            j += 1
        run = list(range(i, j))  # comments and preprocessor lines before code token j
        nxt = j if j < n else None
        top = nxt is None or (depth[nxt] == 0 and toks[nxt].text != "}")
        out.extend(_gap(toks, prev, run, nxt, blank, top))
        if nxt is None:
            break
        out.append(toks[nxt].text)
        prev = nxt
        i = nxt + 1
    return "".join(out).strip("\n") + "\n"


def _gap(toks, prev, run, nxt, blank, top):
    """The text from after code token prev to before code token nxt (either may be None)."""
    out = []
    # comments that end the previous line of code
    k = 0
    while (
        k < len(run)
        and prev is not None
        and toks[run[k]].kind == "comment"
        and not _nl(toks[run[k]].ws)
        and (k == 0 or not toks[run[k - 1]].text.startswith("//"))
    ):
        out += [" ", toks[run[k]].text]
        k += 1
    after_trailing = k > 0
    rest = run[k:]
    pps = [r for r in rest if toks[r].kind == "pp"]
    last_line_comment = after_trailing and toks[run[k - 1]].text.startswith("//")

    if not rest:
        if nxt is None:
            return out
        if prev is None:
            return out
        if blank[nxt]:
            out.append("\n\n")
        elif last_line_comment or (after_trailing and _nl(toks[nxt].ws)):
            out.append("\n")
        else:
            out.append(" ")
        return out

    # the boundary before the first comment or preprocessor line on its own line
    first = rest[0]
    if prev is None and not after_trailing:
        sep = ""
    elif pps:
        sep = "\n\n" if top and _pp_name(toks[pps[0]].text) not in PP_CLOSE else "\n"
    elif nxt is not None:
        sep = "\n\n" if blank[nxt] else "\n"
    else:
        sep = "\n\n" if top else "\n"
    out += [sep, toks[first].text]
    for a, b in zip(rest, rest[1:]):
        ws = toks[b].ws
        if toks[a].kind == "pp" or toks[b].kind == "pp" or toks[a].text.startswith("//"):
            sep = "\n\n" if ws.count("\n") >= 2 else "\n"
        else:
            sep = _keep(ws)
        out += [sep, toks[b].text]
    if nxt is not None:
        last = toks[rest[-1]]
        if last.kind == "pp":
            sep = "\n\n" if top and _pp_name(last.text) not in PP_OPEN else "\n"
        else:
            sep = _keep(toks[nxt].ws)
            if last.text.startswith("//") and sep == " ":
                sep = "\n"
        out.append(sep)
    return out


# ---------------------------------------------------------------------------------------------
# Driver


def find_clang_format():
    cands = []
    if os.environ.get("CLANG_FORMAT"):
        cands.append(os.environ["CLANG_FORMAT"])
    cands.append(os.path.join(ROOT, ".venv", "bin", "clang-format"))
    major = CLANG_FORMAT_VERSION.split(".")[0]
    for name in (f"clang-format-{major}", "clang-format"):
        p = shutil.which(name)
        if p:
            cands.append(p)
    seen = []
    for c in cands:
        if not os.path.isfile(c) or not os.access(c, os.X_OK):
            continue
        try:
            out = subprocess.run([c, "--version"], capture_output=True, text=True).stdout
        except OSError:
            continue
        m = re.search(r"version (\d+\.\d+\.\d+)", out)
        v = m.group(1) if m else "?"
        if v == CLANG_FORMAT_VERSION:
            return c
        seen.append(f"{c} ({v})")
    sys.exit(
        f"format.py: needs clang-format {CLANG_FORMAT_VERSION} exactly (other versions lay out "
        f"code differently); found: {', '.join(seen) or 'none'}.\n"
        f"Run it in `nix develop` (the flake's clang-unwrapped provides it), "
        f"or set CLANG_FORMAT=/path/to/clang-format."
    )


def _clang_format(text, path, clang_format):
    style = f"--style=file:{CONFIG}"
    if os.path.relpath(os.path.abspath(path), ROOT).replace(os.sep, "/") in NO_INSERT_BRACES:
        # .clang-format (found from the assumed path, which lies in the tree) less InsertBraces
        style = "--style={BasedOnStyle: InheritParentConfig, InsertBraces: false}"
    # latin-1 maps every byte to one character and back, so any encoding passes through
    res = subprocess.run(
        [clang_format, style, f"--assume-filename={os.path.abspath(path)}"],
        input=text.encode("latin-1"),
        capture_output=True,
    )
    if res.returncode != 0:
        raise RuntimeError(f"{path}: clang-format failed: {res.stderr.decode(errors='replace')}")
    return res.stdout.decode("latin-1")


def find_uncrustify():
    p = os.environ.get("UNCRUSTIFY") or shutil.which("uncrustify")
    if not p:
        sys.exit("format.py: --uncrustify needs uncrustify on PATH (or set UNCRUSTIFY=/path/to/it)")
    return p


def _uncrustify(text, path, uncrustify):
    """text with the blank lines uncrustify adds. Only the blank lines are taken from its output:
    its non-blank lines must be text's with whitespace changes only, or text stays as it is (with
    a warning)."""
    ours = text.split("\n")
    # uncrustify cannot parse a bit-field width at the start of a line, which is where clang-format
    # puts it when the field's trailing comment is long; it is fed those fields on one line.
    # start[j] is the line of ours that line j of what it is fed begins at.
    fed, start = [], []
    i = 0
    while i < len(ours):
        if (i + 1 < len(ours) and BITFIELD_WIDTH_RE.match(ours[i + 1]) and ours[i].strip()
                and not ours[i].rstrip().endswith((";", "{", "}", ","))):
            fed.append(ours[i].rstrip() + " " + ours[i + 1].strip())
            start.append(i)
            i += 2
        else:
            fed.append(ours[i])
            start.append(i)
            i += 1
    res = subprocess.run(
        [uncrustify, "-q", "-l", "C", "-c", UNCRUSTIFY_CONFIG],
        input="\n".join(fed).encode("latin-1"),
        capture_output=True,
    )
    if res.returncode != 0:
        why = f"exit status {res.returncode}"
    else:
        theirs = res.stdout.decode("latin-1").split("\n")
        blank_before = set()  # indices into ours of the lines uncrustify puts a blank line before
        k = 0
        for i, line in enumerate(theirs):
            if not line.strip():
                if i and theirs[i - 1].strip():
                    blank_before.add(start[k] if k < len(start) else len(ours))
                continue
            while k < len(fed) and not fed[k].strip():
                k += 1
            if k >= len(fed) or "".join(line.split()) != "".join(fed[k].split()):
                why = "it changed more than whitespace"
                break
            k += 1
        else:
            out = []
            for i, line in enumerate(ours):
                if i in blank_before and out and out[-1].strip() and line.strip():
                    out.append("")
                out.append(line)
            return "\n".join(out)
    print(f"format.py: {os.path.relpath(path)}: uncrustify skipped ({why})", file=sys.stderr)
    return text


def _layout(text, path, clang_format, uncrustify):
    out = _clang_format(text, path, clang_format)
    return _uncrustify(out, path, uncrustify) if uncrustify else out


def format_bytes(data, path, clang_format, uncrustify=None):
    src = data.decode("latin-1")
    out = _layout(prepass(src), path, clang_format, uncrustify)
    # A second round only for the blank lines around brace initializers that came out taller
    # than one line; blank lines between top-level items do not change how lines are broken.
    tall = tall_items(out)
    if tall:
        out = _layout(prepass(out, tall), path, clang_format, uncrustify)
    return out.encode("latin-1")


def collect(paths):
    files = []
    for p in paths:
        if os.path.isdir(p):
            for dp, dns, fns in os.walk(p):
                dns.sort()
                files += [os.path.join(dp, f) for f in sorted(fns) if f.endswith((".c", ".h"))]
        elif os.path.isfile(p):
            files.append(p)
        else:
            sys.exit(f"format.py: no such file or directory: {p}")
    return files


def main():
    ap = argparse.ArgumentParser(
        description="Format the C sources (default: every .c/.h under src/ and include/)."
    )
    ap.add_argument("paths", nargs="*", help="files or directories")
    g = ap.add_mutually_exclusive_group()
    g.add_argument("--check", action="store_true", help="exit 1 if a file is not formatted")
    g.add_argument("--stdout", action="store_true", help="print the result instead of writing")
    g.add_argument("--prepass", action="store_true", help="print the pre-pass output only")
    ap.add_argument(
        "--uncrustify",
        action=argparse.BooleanOptionalAction,
        default=os.environ.get("FORMAT_UNCRUSTIFY", "1") == "1",
        help="add blank lines between statements with uncrustify (see .uncrustify.cfg; default on)",
    )
    ap.add_argument("-j", type=int, default=os.cpu_count() or 4, help="parallel jobs")
    args = ap.parse_args()

    files = collect(args.paths or [os.path.join(ROOT, d) for d in DEFAULT_DIRS])
    if args.prepass:
        for f in files:
            with open(f, "rb") as fh:
                sys.stdout.buffer.write(prepass(fh.read().decode("latin-1")).encode("latin-1"))
        return 0
    clang_format = find_clang_format()
    uncrustify = find_uncrustify() if args.uncrustify else None

    def work(f):
        with open(f, "rb") as fh:
            data = fh.read()
        return f, data, format_bytes(data, f, clang_format, uncrustify)

    bad = []
    with concurrent.futures.ThreadPoolExecutor(args.j) as ex:
        for f, old, new in ex.map(work, files):
            if args.stdout:
                sys.stdout.buffer.write(new)
            elif old != new:
                bad.append(f)
                if not args.check:
                    with open(f, "wb") as fh:
                        fh.write(new)
    if args.check:
        for f in bad:
            print(os.path.relpath(f), file=sys.stderr)
        if bad:
            print(f"{len(bad)} file(s) not formatted: run tools/format.py", file=sys.stderr)
            return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
