#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"

mkdir -p "$HOME/Library/Audio/Plug-Ins/CLAP" \
         "$HOME/Library/Audio/Plug-Ins/VST3" \
         "$HOME/Library/Audio/Plug-Ins/Components" \
         "$HOME/Applications"

copy_bundle() {
    local src="$1"
    local dst="$2"
    if [[ -e "$src" ]]; then
        rm -rf "$dst"
        cp -R "$src" "$dst"
        xattr -dr com.apple.quarantine "$dst" 2>/dev/null || true
        echo "Installed -> $dst"
    fi
}

copy_bundle "$ROOT_DIR/The Bell Room.clap"      "$HOME/Library/Audio/Plug-Ins/CLAP/The Bell Room.clap"
copy_bundle "$ROOT_DIR/The Bell Room.vst3"      "$HOME/Library/Audio/Plug-Ins/VST3/The Bell Room.vst3"
copy_bundle "$ROOT_DIR/The Bell Room.component" "$HOME/Library/Audio/Plug-Ins/Components/The Bell Room.component"
copy_bundle "$ROOT_DIR/The Bell Room.app"       "$HOME/Applications/The Bell Room.app"

echo "Done! Rescan plugins in your DAW."
