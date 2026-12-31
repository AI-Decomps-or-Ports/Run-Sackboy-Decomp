#!/usr/bin/env python3
"""Puts the functions of a source file in the order that they have in the original library. The order decides where
private variables lie in their common block, which some functions need to match (docs/MATCHING.md, "Source files of the
original").

Only functions that stand in the wrong place are moved, with the comment above them. Helpers (macros, static and inline
functions) go in front of the first function, because they may be needed earlier now. Compile and verify afterwards:
declarations of functions that are used before they are defined have to be added by hand.

usage: tools/verify.py && tools/sort_functions.py src/AppMain.cpp"""
import os
import re
import sys

import file_map
import verify

NO_FUNCTION = re.compile(r"(namespace|struct|class|enum|extern|union)\b")
ONE_LINE_HEAD = re.compile(r"[A-Za-z_~].*\)( const)?( :.*)? \{.*$")
OPEN_HEAD = re.compile(r"[A-Za-z_~][^;={]*[,(]$|[A-Za-z_][^;={]*\)\s*:?$")


def split(text):
    """The parts of a source file as (function head or None, text)."""
    lines, parts, other, i = text.split("\n"), [], [], 0
    while i < len(lines):
        line = lines[i]
        if NO_FUNCTION.match(line) or not (ONE_LINE_HEAD.match(line) or OPEN_HEAD.match(line)):
            other.append(line)
            i += 1
            continue
        end = i
        while not (lines[end].rstrip() == "}" or end == i and line.rstrip().endswith("}")
                   or re.match(r" {1,7}\S.*\{\}$", lines[end])):
            end += 1
        start = len(other)
        while start and re.match(r"/\*| \*|//|    |__attribute__", other[start - 1]):
            start -= 1
        if start < len(other) and not re.match(r"/\*|//", other[start]):
            start = len(other)
        if other[:start]:
            parts.append((None, "\n".join(other[:start])))
        parts.append((" ".join(lines[i:end + 1]).split("{")[0], "\n".join(other[start:] + lines[i:end + 1])))
        other, i = [], end + 1
    if other:
        parts.append((None, "\n".join(other)))
    return parts


def addresses(path, parts):
    """The original address of each part; None for helpers and other text."""
    retail = verify.Retail("game/libRSBR.so")
    game, normal, by_name = retail.game_functions(), file_map.strong_names(retail), {}
    obj = verify.Obj("build/" + os.path.basename(path)[:-4] + ".o")
    for name, _, _, _ in sorted(obj.functions(), key=lambda f: (f[1], f[2])):
        if name in normal and retail.funcs[name][0] in game:
            address = retail.funcs[name][0]
            by_name.setdefault(game[address][2].split("(")[0].split("::")[-1], []).append(address)
    out = []
    for head, _ in parts:
        found = None
        if head and not re.search(r"\b(static|inline)\b", head):
            name = re.search(r"(~?\w+|operator\S+)\s*\(", head).group(1)
            found = by_name[name].pop(0) if by_name.get(name) else None
            if re.search(r"\b(\w+)::~?\1\s*\(", head) and by_name.get(name):
                by_name[name].pop(0)                         # constructors and destructors exist twice
        out.append(found)
    return out


def main():
    path = sys.argv[1]
    parts = split(open(path).read())
    rows = list(zip(addresses(path, parts), parts))
    in_order = file_map.longest_order([a for a, _ in rows if a])
    moved = sorted((r for r in rows if r[0] and r[0] not in in_order), key=lambda r: r[0])
    if not moved:
        return
    rows = [r for r in rows if r not in moved]
    for row in moved:
        before = [k for k, (a, _) in enumerate(rows) if a and a < row[0]]
        place = max(before, key=lambda k: rows[k][0]) + 1 if before else min(k for k, (a, _) in enumerate(rows) if a)
        rows.insert(place, row)
        print("moved", re.sub(r"\s+", " ", row[1][0]))
    first = min(k for k, (a, _) in enumerate(rows) if a)
    helpers = [r for r in rows[first:] if not r[0] and r[1][1].strip() and not r[1][1].startswith(("}", "\n}"))]
    rows = rows[:first] + helpers + [r for r in rows[first:] if r not in helpers]
    open(path, "w").write("\n".join(text for _, (_, text) in rows))


if __name__ == "__main__":
    main()
