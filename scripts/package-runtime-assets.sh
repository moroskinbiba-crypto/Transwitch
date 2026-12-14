#!/usr/bin/env bash
set -euo pipefail

DESTINATION="${1:?usage: package-runtime-assets.sh <sdmc-deskNX-directory>}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
FONT_DIR="$DESTINATION/media/fonts"
ICON_DIR="$DESTINATION/media/icons"
mkdir -p "$FONT_DIR" "$ICON_DIR"
cp "$REPO_ROOT"/assets/icons/*.svg "$ICON_DIR"/

FONT_SOURCE_REV="7a92fad970e79826733300494456a860f010669a" # immutable Google Fonts snapshot (2026-12-10)
FONT_SOURCE_BASE="https://raw.githubusercontent.com/google/fonts/${FONT_SOURCE_REV}"

fetch() {
    local url="$1"
    local destination="$2"
    curl --fail --location --silent --show-error --retry 3 --retry-delay 1 \
        "$url" -o "$destination"
    test -s "$destination"
}

# These open-source Google Fonts families include Cyrillic and Cyrillic Extended.
# Variable Noto/Open Sans are supported by the bundled FreeType/SDL_ttf build.
fetch "${FONT_SOURCE_BASE}/ofl/notosans/NotoSans%5Bwdth%2Cwght%5D.ttf" "$FONT_DIR/NotoSans.ttf"
fetch "${FONT_SOURCE_BASE}/ofl/opensans/OpenSans%5Bwdth%2Cwght%5D.ttf" "$FONT_DIR/OpenSans.ttf"
fetch "${FONT_SOURCE_BASE}/ofl/notosansmono/NotoSansMono%5Bwdth%2Cwght%5D.ttf" "$FONT_DIR/NotoSansMono.ttf"

fetch "${FONT_SOURCE_BASE}/ofl/notosans/OFL.txt" "$FONT_DIR/NotoSans-OFL.txt"
fetch "${FONT_SOURCE_BASE}/ofl/opensans/OFL.txt" "$FONT_DIR/OpenSans-OFL.txt"
fetch "${FONT_SOURCE_BASE}/ofl/notosansmono/OFL.txt" "$FONT_DIR/NotoSansMono-OFL.txt"

cat > "$FONT_DIR/README.txt" <<'EOF'
DeskNX built-in fonts
=====================

Noto Sans — Noto Project Authors — SIL Open Font License 1.1.
Open Sans — The Open Sans Project Authors — SIL Open Font License 1.1.
Noto Sans Mono — The Noto Project Authors — SIL Open Font License 1.1.

All three families include Cyrillic glyphs. Select a font in DeskNX:
Settings > Choose custom font > media/fonts.
The matching OFL license files are included beside each font.
EOF

python3 "$REPO_ROOT/scripts/check-font-assets.py" "$FONT_DIR"

echo "Packaged DeskNX fonts:"
ls -lh "$FONT_DIR"/*.ttf


cat > "$ICON_DIR/README.txt" <<'EOF'
DeskNX vector controls
======================

The SVG controls in this folder are source vector artwork. DeskNX rasterizes
these small files once at startup and caches the resulting textures. If this
folder is absent, the launcher uses the embedded SVG fallback set.
EOF

echo "Packaged DeskNX SVG icons:"
ls -lh "$ICON_DIR"/*.svg
