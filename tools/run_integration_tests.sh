#!/usr/bin/env bash
# Runs the headless Godot integration tests. Fails on a non-zero Godot exit code, or on any
# "ERROR:" / "SCRIPT ERROR:" line printed outside an EXPECT_ERRORS_BEGIN/END block.
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GODOT="${GODOT:-$ROOT/tools/godot/godot}"
LOG="$(mktemp -t amplitude_godot_tests.XXXXXX)"
trap 'rm -f "$LOG"' EXIT

# Everything after "--" is a user arg: tests control startup themselves.
"$GODOT" --headless --path "$ROOT/demo" -s res://tests/run_tests.gd -- --no-amplitude-autostart 2>&1 | tee "$LOG"
godot_status=${PIPESTATUS[0]}

unexpected=$(sed $'s/\x1b\\[[0-9;]*m//g' "$LOG" | awk '
	/EXPECT_ERRORS_BEGIN/ { skip = 1; next }
	/EXPECT_ERRORS_END/ { skip = 0; next }
	!skip && /^(SCRIPT )?ERROR:/ { print }
')

status=0
if [[ $godot_status -ne 0 ]]; then
	echo "FAILED: Godot exited with status $godot_status" >&2
	status=1
fi
if [[ -n "$unexpected" ]]; then
	echo "FAILED: unexpected errors outside EXPECT_ERRORS blocks:" >&2
	echo "$unexpected" >&2
	status=1
fi
exit $status
