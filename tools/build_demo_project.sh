#!/usr/bin/env bash
# Builds the demo Amplitude project (demo/amplitude) into demo/amplitude/build.
# Pass --package to also produce demo/amplitude/build.ampk with the SDK ampk tool.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
: "${AM_SDK_PATH:?AM_SDK_PATH must point to an installed Amplitude SDK}"

if command -v python3 >/dev/null 2>&1; then
	PYTHON=python3
else
	PYTHON=python
fi

if [[ -x "$AM_SDK_PATH/bin/flatc" ]]; then
	FLATC="$AM_SDK_PATH/bin/flatc"
elif command -v flatc >/dev/null 2>&1; then
	FLATC="$(command -v flatc)"
else
	echo "flatc not found: install it (brew install flatbuffers) or provide \$AM_SDK_PATH/bin/flatc" >&2
	exit 1
fi

"$PYTHON" "$AM_SDK_PATH/scripts/build_project.py" \
	-p "$ROOT/demo/amplitude/sources" \
	-b "$ROOT/demo/amplitude/build" \
	-f "$FLATC" \
	-s "$AM_SDK_PATH/schemas"

# Sound files are read from <build>/data (see Sound::Initialize); mirror the project data dir there.
mkdir -p "$ROOT/demo/amplitude/build/data"
# Portable copy (no rsync on Windows runners): copy everything, then drop Godot import files and .gitkeep.
cp -R "$ROOT/demo/amplitude/data/." "$ROOT/demo/amplitude/build/data/"
find "$ROOT/demo/amplitude/build/data" \( -name '*.import' -o -name '.gitkeep' \) -type f -delete

if [[ "${1:-}" == "--package" ]]; then
	# ampk requires every asset directory to exist, even the empty ones.
	for dir in attenuators collections effects events pipelines rtpc soundbanks sounds switch_containers switches environments; do
		mkdir -p "$ROOT/demo/amplitude/build/$dir"
	done
	"$AM_SDK_PATH/bin/ampk" "$ROOT/demo/amplitude/build" "$ROOT/demo/amplitude/build.ampk"
fi
