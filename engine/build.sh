#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export MACOSX_DEPLOYMENT_TARGET=14.0
mkdir -p bin qa
[ -s data/spires ] || { echo "Run python3 engine/resources.py from the repository root first." >&2; exit 1; }
bash tests
bash compileModel
bash link
bash makeIcon
APP="${1:-$PWD/호그와트 서바이벌.app}"
D="$APP/Contents"
mkdir -p "$D/MacOS" "$D/Resources"
cp bin/moonward "$D/MacOS/Moonward"
cp Info.plist "$D"
cp bin/Moonward.icns data/engine.metal data/day.sky "$D/Resources/"
cp data/{base,bump,spires,lake.pcm,Nocturne.wav,drain.pcm} "$D/Resources/"
plutil -lint "$D/Info.plist"
codesign -s - --force "$APP"
codesign -v --strict "$APP"
"$D/MacOS/Moonward" --bench
"$D/MacOS/Moonward" --route
