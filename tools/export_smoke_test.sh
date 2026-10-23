#!/usr/bin/env bash
# Headless export smoke test: exports the demo with --export-pack in both packaging modes and checks the pack
# contents and the export log. Needs AM_SDK_PATH (build + ampk) and a Godot 4.3 editor build of the plugin.
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
: "${AM_SDK_PATH:?AM_SDK_PATH must point to an installed Amplitude SDK}"
GODOT="$ROOT/tools/godot/godot"
STALE="$ROOT/demo/amplitude/build.ampk"
TMP="$(mktemp -d)"
FAILED=0

# Godot may re-save these files; put back exactly what was there before (local edits included).
SNAPSHOTS=(demo/main.tscn demo/project.godot)
mkdir -p "$TMP/snapshots"
for f in "${SNAPSHOTS[@]}"; do cp "$ROOT/$f" "$TMP/snapshots/$(basename "$f")"; done

cleanup() {
	rm -f "$STALE"
	for f in "${SNAPSHOTS[@]}"; do
		cmp -s "$ROOT/$f" "$TMP/snapshots/$(basename "$f")" || cp "$TMP/snapshots/$(basename "$f")" "$ROOT/$f"
	done
	rm -rf "$TMP"
}
trap cleanup EXIT

fail() {
	echo "FAIL: $*" >&2
	FAILED=1
}

bash "$ROOT/tools/build_demo_project.sh" || { echo "demo build failed" >&2; exit 1; }
rm -f "$STALE"
"$GODOT" --headless --path "$ROOT/demo" --import >/dev/null 2>&1

run_preset() {
	local preset="$1" name="$2" mode="$3"
	local before=$FAILED
	local pack="$TMP/$name.zip" log="$TMP/$name.log" list="$TMP/$name.list"
	if ! "$GODOT" --headless --path "$ROOT/demo" --export-pack "$preset" "$pack" >"$log" 2>&1; then
		echo "--- $name log ---" >&2
		cat "$log" >&2
		fail "$name: Godot export-pack failed (missing export templates?)"
		return
	fi
	if grep -q "ERROR:" "$log"; then
		grep "ERROR:" "$log" >&2
		fail "$name: the export log has ERROR lines"
	fi
	if [[ ! -f "$pack" ]]; then
		fail "$name: no pack was written"
		return
	fi
	unzip -l "$pack" >"$list"
	if grep -qE " amplitude/sources/" "$list"; then fail "$name: pack contains amplitude/sources/"; fi
	if grep -qE " amplitude/build/.*\.import$" "$list"; then fail "$name: pack contains a .import file under amplitude/build"; fi
	if [[ "$mode" == "loose" ]]; then
		grep -qE " amplitude/build/pc\.config\.amconfig$" "$list" || fail "$name: pack lacks amplitude/build/pc.config.amconfig"
		grep -qE " amplitude/build/data/beep\.wav$" "$list" || fail "$name: pack lacks amplitude/build/data/beep.wav"
		if grep -qE " amplitude/build\.ampk$" "$list"; then fail "$name: pack contains amplitude/build.ampk"; fi
	else
		grep -qE " amplitude/build\.ampk$" "$list" || fail "$name: pack lacks amplitude/build.ampk"
		if grep -qE " amplitude/build/" "$list"; then fail "$name: pack contains an amplitude/build/ entry"; fi
	fi
	if [[ $FAILED -eq $before ]]; then echo "PASS: $name"; fi
}

# A stale package in the project must not leak into the loose export.
echo stale >"$STALE"
run_preset "macOS Loose" loose loose
rm -f "$STALE"
run_preset "macOS Ampk" ampk ampk

if [[ $FAILED -ne 0 ]]; then
	echo "export smoke test FAILED" >&2
	exit 1
fi
echo "export smoke test PASSED"
