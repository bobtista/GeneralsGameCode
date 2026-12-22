#!/usr/bin/env python3
"""Fails when engine code chooses between two compiled paths with GGC_RENDER_BACKEND_BGFX.

The multi render backend build compiles the D3D8 and bgfx backends together, so engine code asks the Renderer at
runtime which backend runs. A conditional group keyed on GGC_RENDER_BACKEND_BGFX with an #else or #elif branch
outside the backend folder brings the compile time choice back. Single sided guards stay allowed.
"""

import os
import re
import sys

MACRO = "GGC_RENDER_BACKEND_BGFX"
SOURCE_ROOTS = ("Core", "Generals", "GeneralsMD", "GenOnline", "Tests", "Dependencies")
SOURCE_SUFFIXES = (".c", ".cpp", ".h", ".hpp", ".inl")
BACKEND_FOLDER = "Core/Libraries/Source/WWVegas/WW3D2/Backend/"

# Files whose two sided guards predate the check. SDL3 builds are bgfx only.
ALLOWLIST = {
    "GeneralsMD/Code/GameEngineDevice/Source/SDL3Device/GameClient/SDL3Mouse.cpp",
}

DIRECTIVE = re.compile(r"^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)$")


def find_two_sided_groups(path):
    groups = []
    stack = []
    with open(path, encoding="utf-8", errors="replace") as source:
        for number, line in enumerate(source, 1):
            match = DIRECTIVE.match(line)
            if not match:
                continue
            kind, rest = match.group(1), match.group(2)
            if kind in ("if", "ifdef", "ifndef"):
                stack.append({"line": number, "keyed": MACRO in rest, "branches": 1})
            elif not stack:
                continue
            elif kind == "elif":
                stack[-1]["branches"] += 1
                stack[-1]["keyed"] = stack[-1]["keyed"] or MACRO in rest
            elif kind == "else":
                stack[-1]["branches"] += 1
            else:
                group = stack.pop()
                if group["keyed"] and group["branches"] > 1:
                    groups.append(group["line"])
    return groups


def main():
    root = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", ".."))
    failures = []
    for top in SOURCE_ROOTS:
        for folder, _, files in os.walk(os.path.join(root, top)):
            for name in files:
                if not name.endswith(SOURCE_SUFFIXES):
                    continue
                path = os.path.join(folder, name)
                relative = os.path.relpath(path, root).replace(os.sep, "/")
                if relative.startswith(BACKEND_FOLDER) or relative in ALLOWLIST:
                    continue
                for line in find_two_sided_groups(path):
                    failures.append(f"{relative}:{line}")
    if failures:
        print(f"Conditional groups keyed on {MACRO} with an #else or #elif branch outside {BACKEND_FOLDER}:")
        for failure in failures:
            print(f"  {failure}")
        print("Ask the Renderer at runtime instead, so the multi render backend build keeps both paths.")
        return 1
    print(f"No two sided {MACRO} guards outside {BACKEND_FOLDER}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
