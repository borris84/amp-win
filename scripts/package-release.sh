#!/bin/bash
# Makes the release zip: amp-win-<arch>.zip with Ampersand.exe, the license and
# a short read-me in an Ampersand folder.
#
#   scripts/package-release.sh <version> <arch: x64|arm64> <build dir> <out dir>
set -euo pipefail
VERSION=$1 ARCH=$2 BUILD=$3 OUT=$4
STAGE=$(mktemp -d)
mkdir -p "$STAGE/Ampersand" "$OUT"
cp "$BUILD/Ampersand.exe" LICENSE "$STAGE/Ampersand/"
cp amp-core/src/rnnoise/COPYING "$STAGE/Ampersand/LICENSE-RNNoise.txt"
sed -e "s/@VERSION@/$VERSION/" -e "s/@ARCH@/$ARCH/" scripts/README-windows.txt | 
    sed 's/$/\r/' > "$STAGE/Ampersand/README.txt"
rm -f "$OUT/amp-win-$ARCH.zip"
(cd "$STAGE" && zip -qr9 - Ampersand) > "$OUT/amp-win-$ARCH.zip"
rm -rf "$STAGE"
echo "$OUT/amp-win-$ARCH.zip"
