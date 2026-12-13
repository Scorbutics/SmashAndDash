#!/usr/bin/env python3
"""The public base holds nothing of the Kanto pack (the plan of the packs : the base public, the Kanto pack private, packs/kanto).

Two checks over the files git tracks (not external/, not packs/ : a pack is its own) :
- every binary file (a picture, a sound, a font...) has its provenance in ASSETS.txt : made by a tool of the repository
  (`tool <path>`, the tool must exist), under a licence (`license <path>`), the author's own (`own`) ; or not clean yet :
  `pack` (it moves to the Kanto pack), `todo <why>` (a provenance unknown : made again by a tool, or removed) ;
- no text file, nor any path, holds a word of the denied list : the brand, the coined names of its items, the species in
  English and in French. The list is kept as hashes (tests/clean/denied.txt) : the base does not list the names.

Until the base is clean, the counts are a ratchet : tests/clean/ceiling.txt holds the most of each count, a count above it
fails (something not clean came in), a count below it says to lower it (--write). Once every count is 0, --strict.

Usage :
  clean_base.py                      the check (ctest sad_clean)
  clean_base.py --report [N]         what is not clean, by kind and folder ; N lines of each
  clean_base.py --write              the ceiling lowered to the counts of now (never raised : --raise, said why in the commit)
  clean_base.py --denied <names.txt> the hashes of the denied words written again, from a list of the pack and the names of
                                     Data/Monsters (while they are in the base)
"""
import fnmatch
import hashlib
import os
import re
import subprocess
import sys
import unicodedata
from collections import Counter, defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MANIFEST = os.path.join(ROOT, "ASSETS.txt")
DENIED = os.path.join(ROOT, "tests", "clean", "denied.txt")
CEILING = os.path.join(ROOT, "tests", "clean", "ceiling.txt")
SKIPPED = re.compile(r"^(external/|packs/|tests/clean/denied\.txt$)")
BINARY_EXTENSIONS = (".png", ".ogg", ".wav", ".mp3", ".ttf", ".otf", ".ico", ".jpg", ".gif", ".bmp", ".zip", ".spv")
KINDS = ("tool", "license", "own", "pack", "todo")
UNCLEAN = ("pack", "todo")
# Where a word is found : the counts are kept per place (the code is renamed, the data moves to the pack...)
PLACES = [("code", re.compile(r"^src/src/")), ("scripts", re.compile(r"^(Data|Levels|src/scripts)/")),
          ("tools", re.compile(r"^tools/")), ("tests", re.compile(r"^tests/")), ("docs", re.compile(r"\.md$|^docs/")),
          ("other", re.compile(r""))]


def tracked():
    # (safe.directory : in a container, as the CI, the checkout is another user's, and git refuses to read it else)
    out = subprocess.run(["git", "-c", "safe.directory=*", "ls-files", "-z", "--cached", "--others", "--exclude-standard"], cwd=ROOT, capture_output=True, check=True).stdout
    return [p for p in out.decode().split("\0") if p and not SKIPPED.search(p) and os.path.isfile(os.path.join(ROOT, p))]


def is_binary(path):
    if path.lower().endswith(BINARY_EXTENSIONS):
        return True
    with open(os.path.join(ROOT, path), "rb") as f:
        head = f.read(8192)
    if b"\0" in head:
        return True
    try:
        head.decode("utf-8")
    except UnicodeDecodeError as e:
        return e.start < len(head) - 4  # a character cut at the end of the head is not a binary
    return False


def glob_regex(pattern):
    """`**` any folders, `*` within a name, `?` a character, `[..]` a class."""
    out, i = "", 0
    while i < len(pattern):
        if pattern.startswith("**/", i):
            out, i = out + "(?:.*/)?", i + 3
        elif pattern.startswith("**", i):
            out, i = out + ".*", i + 2
        elif pattern[i] == "*":
            out, i = out + "[^/]*", i + 1
        elif pattern[i] == "?":
            out, i = out + "[^/]", i + 1
        elif pattern[i] == "[":
            end = pattern.index("]", i)
            out, i = out + pattern[i:end + 1], end + 1
        else:
            out, i = out + re.escape(pattern[i]), i + 1
    return re.compile(out + "$")


def manifest():
    """The lines of ASSETS.txt : (pattern, regex, kind, argument, line number) ; the first that matches a file wins."""
    rules, errors = [], []
    with open(MANIFEST, encoding="utf-8") as f:
        for number, line in enumerate(f, 1):
            line = line.split("#", 1)[0].strip()
            if not line:
                continue
            parts = line.split(None, 2)
            if len(parts) < 2 or parts[1] not in KINDS:
                errors.append(f"ASSETS.txt:{number}: <pattern> <{'|'.join(KINDS)}> [argument] expected : {line}")
                continue
            pattern, kind, argument = parts[0], parts[1], parts[2] if len(parts) > 2 else ""
            if kind in ("tool", "license") and not argument:
                errors.append(f"ASSETS.txt:{number}: {kind} names its file")
            for named in argument.split() if kind in ("tool", "license") else []:
                if not os.path.exists(os.path.join(ROOT, named)):
                    errors.append(f"ASSETS.txt:{number}: {named} does not exist")
            rules.append((pattern, glob_regex(pattern), kind, argument, number))
    return rules, errors


def normal(word):
    word = unicodedata.normalize("NFKD", word)
    return "".join(c for c in word if c.isalnum() and not unicodedata.combining(c)).lower()


def digest(word):
    return hashlib.sha256(("sad-clean:" + word).encode()).hexdigest()[:16]


TOKEN = re.compile(r"[A-Z]+(?![a-z])|[A-Z]?[a-zà-ÿ]+|[0-9]+|[^\W\d_]+")


def words(text):
    """The words of a text and their pairs glued (two words written apart, a name in CamelCase : their parts)."""
    tokens = [normal(t) for t in TOKEN.findall(unicodedata.normalize("NFC", text))]
    tokens = [t for t in tokens if t]
    for i, token in enumerate(tokens):
        yield token
        if i + 1 < len(tokens):
            yield token + tokens[i + 1]


def denied():
    with open(DENIED, encoding="utf-8") as f:
        return {line.strip() for line in f if line.strip() and not line.startswith("#")}


def scan():
    rules, errors = manifest()
    hashes = denied()
    used = set()
    binaries = defaultdict(list)       # kind -> paths
    hits = defaultdict(list)           # place -> "path:line"
    for path in tracked():
        if is_binary(path):
            rule = next((r for r in rules if r[1].match(path)), None)
            if rule is None:
                binaries["unknown"].append(path)
            else:
                used.add(rule[4])
                binaries[rule[2]].append(path)
            found = [f"{path}: (its path)"] if any(digest(w) in hashes for w in words(path)) else []
        else:
            found = []
            if any(digest(w) in hashes for w in words(path)):
                found.append(f"{path}: (its path)")
            with open(os.path.join(ROOT, path), encoding="utf-8", errors="replace") as f:
                for number, line in enumerate(f, 1):
                    if any(digest(w) in hashes for w in words(line)):
                        found.append(f"{path}:{number}: {line.strip()[:120]}")
        if found:
            place = next(name for name, regex in PLACES if regex.search(path))
            hits[place].extend(found)
    for pattern, _, kind, _, number in rules:
        if number not in used:
            errors.append(f"ASSETS.txt:{number}: {pattern} matches no binary file")
    return binaries, hits, errors


def counts(binaries, hits):
    result = Counter()
    for kind in UNCLEAN + ("unknown",):
        result[f"binary.{kind}"] = len(binaries.get(kind, []))
    for place, _ in PLACES:
        result[f"words.{place}"] = len(hits.get(place, []))
    return result


def read_ceiling():
    if not os.path.exists(CEILING):
        return Counter()
    result = Counter()
    with open(CEILING, encoding="utf-8") as f:
        for line in f:
            line = line.split("#", 1)[0].split()
            if len(line) == 2:
                result[line[0]] = int(line[1])
    return result


def write_ceiling(now, raise_it):
    old = read_ceiling()
    keys = sorted(set(now) | set(old))
    lines = ["# The most of each count of tests/clean_base.py (the binary files not clean, the lines with a denied word, by place).",
             "# Lowered as the base gets clean (clean_base.py --write) ; never raised but on purpose (--raise)."]
    for key in keys:
        value = now[key] if raise_it or key not in old else min(old[key], now[key])
        lines.append(f"{key} {value}")
    with open(CEILING, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")


def folder(path):
    parts = path.split("/")
    return "/".join(parts[:2]) if len(parts) > 2 else parts[0]


def report(binaries, hits, lines):
    for kind in ("unknown",) + UNCLEAN:
        paths = binaries.get(kind, [])
        if not paths:
            continue
        print(f"== binary files : {kind} ({len(paths)})")
        for name, count in sorted(Counter(folder(p) for p in paths).items()):
            print(f"  {count:5}  {name}")
        for path in sorted(paths)[:lines]:
            print(f"         {path}")
    for place, _ in PLACES:
        found = hits.get(place, [])
        if not found:
            continue
        print(f"== denied words : {place} ({len(found)} lines)")
        for name, count in sorted(Counter(folder(f.split(":")[0]) for f in found).items(), key=lambda x: -x[1])[:15]:
            print(f"  {count:5}  {name}")
        for line in found[:lines]:
            print(f"         {line}")


def write_denied(names):
    words_ = set()
    with open(names, encoding="utf-8") as f:
        for line in f:
            if line.strip() and not line.startswith("#"):
                words_.add(normal(line))
    excluded = {normal(w) for w in ("Golem", "Électrode")}
    # (The species of the base while they are there, of the pack once moved : the folder of the list's pack)
    pack = os.path.dirname(os.path.dirname(os.path.abspath(names)))
    folders = [os.path.join(ROOT, "Data", "Monsters"), os.path.join(pack, "Data", "Monsters")]
    for name in [os.path.join(d, n) for d in folders if os.path.isdir(d) for n in os.listdir(d)]:
        with open(name, encoding="utf-8", errors="replace") as f:
            for line in f:
                if line.startswith("name="):
                    word = normal(line[5:])
                    if word and word not in excluded:
                        words_.add(word)
    os.makedirs(os.path.dirname(DENIED), exist_ok=True)
    with open(DENIED, "w", encoding="utf-8") as f:
        f.write("# The hashes of the words the base must not hold (tests/clean_base.py --denied) : the names stay in the pack.\n")
        f.write("\n".join(sorted(digest(w) for w in words_)) + "\n")
    print(f"{len(words_)} words -> {os.path.relpath(DENIED, ROOT)}")


def main():
    args = sys.argv[1:]
    if args[:1] == ["--denied"]:
        write_denied(args[1])
        return 0
    binaries, hits, errors = scan()
    now = counts(binaries, hits)
    if args[:1] == ["--report"]:
        report(binaries, hits, int(args[1]) if len(args) > 1 else 5)
    if "--write" in args or "--raise" in args:
        write_ceiling(now, "--raise" in args)
    ceiling = read_ceiling()
    failed = list(errors)
    if binaries.get("unknown"):
        failed += [f"{p}: a binary file without its provenance in ASSETS.txt" for p in binaries["unknown"]]
    for key, value in sorted(now.items()):
        limit = 0 if "--strict" in args else ceiling.get(key, 0)
        if value > limit:
            failed.append(f"{key} : {value}, more than {limit} (clean_base.py --report : what ; a pack's file goes to packs/)")
        elif value < limit and "--write" not in args:
            print(f"{key} : {value}, under its ceiling {limit} : lower it (clean_base.py --write)")
    print("clean : " + ", ".join(f"{k} {v}" for k, v in sorted(now.items())))
    for line in failed:
        print(line)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
