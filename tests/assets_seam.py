#!/usr/bin/env python3
"""The files are read through ska::Assets (skabase Base/IO/Assets.h), never by a std::ifstream : the data, the scripts, the saves and the
worlds come from where the platform keeps them (a folder ; the package of an Android app, Core/SDLAssets.h). The writes stay std::ofstream /
std::filesystem. This test lists the std::ifstream of the game and of the engine but the few allowed below ; exit 1 when there is one."""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FOLDERS = ["src/src", "external/ska"]
# (Third parties, the tests and their tools, the command line tools of skalang : not the game)
SKIPPED = re.compile(r"external/ska/external/(SDL3|doctest|glm|gsl|chipmunk|stb|skalang/external)|/test/|/tests?/|_test\.cpp$|external/ska/(build|resources)/")
ALLOWED = {
    # The folder reader itself
    "external/ska/external/skabase/src/src/Base/IO/Assets.cpp",
    "external/ska/external/skabase/src/src/Base/IO/Assets.h",
    # The command line tools of skalang (a file given to them)
    "external/ska/external/skalang/bytecode/runner/src/main.cpp",
    "external/ska/external/skalang/bytecode/checker/src/main.cpp",
    # The bytecode written and read again per script (not used by the game : both ways in files)
    "external/ska/external/skalang/bytecode/serializer/src/Serializer/BytecodeSerializationStrategy.cpp",
    # The command line of the process, to start it again in a save (Linux's /proc/self/cmdline : not a file of the game)
    "src/src/Game/Gameplay/Data/Restart.cpp",
}
WORD = re.compile(r"\bifstream\b")


def main():
    found = []
    for folder in FOLDERS:
        for base, _, files in os.walk(os.path.join(ROOT, folder)):
            for name in files:
                if not name.endswith((".cpp", ".h", ".hpp")):
                    continue
                path = os.path.relpath(os.path.join(base, name), ROOT)
                if SKIPPED.search(path) or path in ALLOWED:
                    continue
                with open(os.path.join(ROOT, path), errors="replace") as f:
                    for number, line in enumerate(f, 1):
                        code = line.split("//")[0]
                        if WORD.search(code):
                            found.append(f"{path}:{number}: {line.strip()}")
    for line in found:
        print(line)
    if found:
        print(f"{len(found)} reads by std::ifstream : read through ska::Assets (Base/IO/Assets.h : read, exists, list, stream)")
        sys.exit(1)
    print("the files are all read through ska::Assets")


main()
