#!/bin/bash
# The Kanto pack against its baseline, the battles (README.md "The baseline") : the same seeded battles in a game of the baseline
# (a worktree of kanto-baseline, built) and in this one with the pack, their "Battle t=" traces compared once the words that may
# differ are made the same (pokemon / chromis, the lines of the C++). Driven (no logic step between two requests), Map.scene before
# each battle : its dice. About 1 min a side.
#   packs/kanto/tools/replay.sh <baseline worktree>        from the repository root ; 0 : identical
set -u
baseline=${1:?"the worktree of the baseline (git worktree add <dir> kanto-baseline, built)"}
here=$(pwd)
out=$here/build/kanto-replay
mkdir -p "$out"
side() { # <repository> <run> <trace>
	(
		cd "$1" || exit 1
		export SKA_RUNS_DIR="$1/build/runs"
		timeout 200 tools/sad-run up "$2" --seed 7 --fixed-step --env SAD_BATTLE_AUTOPLAY=1 --env SKA_JOBS=lockstep >/dev/null 2>&1 || { echo "$2 : up failed"; exit 1; }
		C="timeout 300 external/ska/tools/ska-console --run $2"
		$C drive >/dev/null
		$C run tools/agent/warp.miniska w_257_252 20 20 >/dev/null
		k=1
		for b in "25 3" "16 5" "74 8 alpha" "54 6" "92 10 champion"; do
			$C eval "Party.setLevel(0, 12)" >/dev/null
			$C eval "Party.heal(0, 999)" >/dev/null
			$C eval "Map.scene($k)" >/dev/null
			echo "$2 : $($C run tools/agent/battle.miniska $b | tail -1)"
			k=$((k + 1))
		done
		timeout 60 tools/sad-run logs "$2" --grep "Battle t=" --strip --tail 0 | sed -E 's/pokemon/chromis/g; s/Pokemon/Chromis/g; s/ l\.[0-9]+\)/)/' > "$3"
		timeout 60 tools/sad-run down "$2" >/dev/null 2>&1
	)
}
side "$baseline" replay-base "$out/baseline.txt" || exit 1
SAD_PACKS=packs/kanto side "$here" replay-kanto "$out/kanto.txt" || exit 1
lines=$(grep -c "uses its skill" "$out/kanto.txt")
if [ "$lines" -eq 0 ]; then echo "no battle fought"; exit 1; fi
if cmp -s "$out/baseline.txt" "$out/kanto.txt"; then echo "identical : $lines skills used ($out)"; else diff "$out/baseline.txt" "$out/kanto.txt" | head -20; exit 1; fi
