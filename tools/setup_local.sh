#!/usr/bin/env bash
# Sets up the local toolchain needed to build and test the Amplitude Godot plugin.
#
# - Installs SCons 4.8.1 for the current user (if missing).
# - Downloads the Godot 4.3-stable macOS universal build into tools/godot/ (if missing).
# - Prints the AM_SDK_PATH export the developer must set.
#
# Idempotent: every step is skipped when its output already exists.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

SCONS_VERSION="4.8.1"
GODOT_VERSION="4.3-stable"
GODOT_ZIP="Godot_v${GODOT_VERSION}_macos.universal.zip"
GODOT_URL="https://github.com/godotengine/godot/releases/download/${GODOT_VERSION}/${GODOT_ZIP}"

GODOT_DIR="${SCRIPT_DIR}/godot"
GODOT_APP="${GODOT_DIR}/Godot.app"
GODOT_LINK="${GODOT_DIR}/godot"
GODOT_ZIP_PATH="${GODOT_DIR}/${GODOT_ZIP}"

SDK_PATH="${REPO_ROOT}/../sdk/sdk"

log() {
	printf '==> %s\n' "$*"
}

# 1. SCons
if command -v scons >/dev/null 2>&1; then
	log "scons already on PATH: $(command -v scons)"
else
	log "Installing scons==${SCONS_VERSION} for the current user"
	python3 -m pip install --user "scons==${SCONS_VERSION}"
fi

USER_BIN="$(python3 -m site --user-base)/bin"
if ! command -v scons >/dev/null 2>&1; then
	log "scons is not on PATH. Add the user scripts directory to PATH:"
	printf '    export PATH="%s:$PATH"\n' "${USER_BIN}"
fi

# 2. Godot
mkdir -p "${GODOT_DIR}"

if [ -x "${GODOT_LINK}" ]; then
	log "Godot already present: ${GODOT_LINK}"
else
	if [ ! -d "${GODOT_APP}" ]; then
		if [ ! -f "${GODOT_ZIP_PATH}" ]; then
			log "Downloading ${GODOT_ZIP}"
			curl --fail --location --retry 3 --output "${GODOT_ZIP_PATH}.part" "${GODOT_URL}"
			mv "${GODOT_ZIP_PATH}.part" "${GODOT_ZIP_PATH}"
		fi
		log "Unzipping ${GODOT_ZIP}"
		unzip -q -o "${GODOT_ZIP_PATH}" -d "${GODOT_DIR}"
	fi
	ln -sf "Godot.app/Contents/MacOS/Godot" "${GODOT_LINK}"
	log "Linked ${GODOT_LINK} -> Godot.app/Contents/MacOS/Godot"
fi

# 3. SDK path hint
log "Set the Amplitude SDK path in your shell profile:"
printf '    export AM_SDK_PATH=%s\n' "$(cd "${SDK_PATH}" 2>/dev/null && pwd || echo "${SDK_PATH}")"

log "Local toolchain ready."
