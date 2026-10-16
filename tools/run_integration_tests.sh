#!/usr/bin/env bash
# Runs the headless Godot integration tests. Fails on a non-zero Godot exit code, or on any
# "ERROR:" / "SCRIPT ERROR:" line printed outside an EXPECT_ERRORS_BEGIN/END block,
# or when a block is never closed or nested, or when a counted block ("EXPECT_ERRORS_BEGIN <n>") does not contain exactly n of them.
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GODOT="${GODOT:-$ROOT/tools/godot/godot}"
LOG="$(mktemp -t amplitude_godot_tests.XXXXXX)"
trap 'rm -f "$LOG"' EXIT

# Everything after "--" is a user arg: tests control startup themselves.
"$GODOT" --headless --path "$ROOT/demo" -s res://tests/run_tests.gd -- --no-amplitude-autostart 2>&1 | tee "$LOG"
godot_status=${PIPESTATUS[0]}

# "EXPECT_WARNINGS_BEGIN <n>" / "EXPECT_WARNINGS_END" delimit a block that must contain exactly n "WARNING:" lines (n is
# required). Warning blocks follow the same unclosed/nested checks as error blocks; an ERROR inside one is still reported.
# "EXPECT_ERRORS_BEGIN <n>" additionally requires exactly n ERROR lines inside the block.
unexpected=$(sed $'s/\x1b\\[[0-9;]*m//g' "$LOG" | awk '
	/EXPECT_WARNINGS_BEGIN/ {
		if (skip || wskip) {
			print "EXPECT_WARNINGS_BEGIN inside an already open EXPECT_ERRORS/EXPECT_WARNINGS block"
		}
		wskip = 1; wseen = 0; wwant = -1
		if (match($0, /EXPECT_WARNINGS_BEGIN +[0-9]+/)) {
			split(substr($0, RSTART, RLENGTH), wparts, " +")
			wwant = wparts[2] + 0
		} else {
			print "EXPECT_WARNINGS_BEGIN needs a count"
		}
		next
	}
	/EXPECT_WARNINGS_END/ {
		if (wskip && wwant >= 0 && wseen != wwant) {
			print "expected exactly " wwant " WARNING line(s) inside an EXPECT_WARNINGS block, got " wseen
		}
		wskip = 0; wwant = -1
		next
	}
	wskip && /^WARNING:/ { wseen++ }
	/EXPECT_ERRORS_BEGIN/ {
		if (skip || wskip) {
			print "EXPECT_ERRORS_BEGIN inside an already open EXPECT_ERRORS block"
		}
		skip = 1; seen = 0; want = -1
		if (match($0, /EXPECT_ERRORS_BEGIN +[0-9]+/)) {
			split(substr($0, RSTART, RLENGTH), parts, " +")
			want = parts[2] + 0
		}
		next
	}
	/EXPECT_ERRORS_END/ {
		if (skip && want >= 0 && seen != want) {
			print "expected exactly " want " ERROR line(s) inside an EXPECT_ERRORS block, got " seen
		}
		skip = 0; want = -1
		next
	}
	skip && /^(SCRIPT )?ERROR:/ { seen++ }
	!skip && /^(SCRIPT )?ERROR:/ { print }
	END {
		if (skip) {
			print "EXPECT_ERRORS block was never closed (EOF inside a block)"
		}
		if (wskip) {
			print "EXPECT_WARNINGS block was never closed (EOF inside a block)"
		}
	}
')

status=0
if [[ $godot_status -ne 0 ]]; then
	echo "FAILED: Godot exited with status $godot_status" >&2
	status=1
fi
if [[ -n "$unexpected" ]]; then
	echo "FAILED: unexpected errors or malformed EXPECT_ERRORS blocks:" >&2
	echo "$unexpected" >&2
	status=1
fi
exit $status
