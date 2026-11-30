#!/bin/bash
# The published site, from a web build (tools/web/build.sh) : index.html, and every other file of the game in a folder
# named by their content, v/<hash>/ (the <base> of the page). A browser keeps each file in its cache on its own (and
# Firefox for Android never keeps index.data, too large) : with fixed names, the cached index.js of a version could read
# the index.data of the next one at the wrong places (garbage in every file of the game).
# Usage : tools/web/site.sh <build directory> <site directory, replaced>
set -euo pipefail
BIN=$(cd "$1/game/bin" && pwd)
SITE=$2
FILES=(index.js index.wasm index.data chunk_worker.js chunk_worker.wasm world_worker.js world_worker.wasm)
VERSION=$(cd "$BIN" && cat "${FILES[@]}" | sha256sum | cut -c1-16)

rm -rf "$SITE"
mkdir -p "$SITE/v/$VERSION"
for file in "${FILES[@]}"; do
	cp "$BIN/$file" "$SITE/v/$VERSION/"
done
# Before the script of the game : every relative address of the page starts from the folder
sed -E "s|<meta charset=\"?utf-8\"?>|&<base href=\"v/$VERSION/\">|" "$BIN/index.html" > "$SITE/index.html"
grep -q "<base href=\"v/$VERSION/\">" "$SITE/index.html" || { echo "No <meta charset> in index.html" >&2; exit 1; }
touch "$SITE/.nojekyll"
echo "The site : $SITE (version $VERSION)"
