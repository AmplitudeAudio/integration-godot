#!/usr/bin/env bash
# Checks the static_plugins build option: links a test plugin into the editor build, then asks the engine for it.
# The editor build is always restored without the plugin. Arguments go to scons.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
GODOT="${GODOT:-$ROOT/tools/godot/godot}"
cd "$ROOT"

trap 'scons target=editor "$@" > /dev/null' EXIT
scons target=editor "$@" static_plugins=GodotTestStatic:tests/static_plugin/test_static_plugin.cpp

AMPLITUDE_EXPECT_STATIC_PLUGIN=1 "$GODOT" --headless --path "$ROOT/demo" -s res://tests/run_tests.gd -- \
	--no-amplitude-autostart --only=test_static_plugin
