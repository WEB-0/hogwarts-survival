#!/bin/bash
# Always stage a private build. Nothing here writes to the live Pages root.
set -euo pipefail
cd "$(dirname "$0")"
case "${1:-}" in
    --wasm)
        # Reuse the shipped scene when working only on gameplay.
        mkdir -p public
        while IFS= read -r file; do cp "../$file" public/; done < web-files.txt
        bash compile-core
        exit 0 ;;
    ""|--media) ;;
    *) echo 'Usage: bash engine/build-web.sh [--wasm|--media]' >&2; exit 64 ;;
esac
[[ -s data/spires ]] || { echo "Run python3 engine/resources.py from the repository root first." >&2; exit 1; }
mkdir -p build public qa
cp ../{index.html,style.css,audio.js,core.js,game.js,i18n.js,map.js,pipeline.js,render.js,scene.js} public/
npm ci --prefix build --no-audit --no-fund --ignore-scripts
cp build/node_modules/fflate/esm/browser.js public/unzip.js
cp build/node_modules/fflate/LICENSE public/fflate-license.txt
cp build/node_modules/@fontsource/noto-serif-kr/files/noto-serif-kr-korean-600-normal.woff2 public/serif.woff2
cp build/node_modules/@fontsource/noto-serif-kr/LICENSE public/font-license.txt
if [[ "${1:-}" == --media ]]; then
    mkdir -p bin
    bash makeIcon
    ffmpeg -loglevel error -y -i bin/crest.png -vf scale=192:192 -frames:v 1 public/hat.png
    python3 pack.py
else
    cp ../{base{0..11}.webp,bump{0..9}.webp,night.webp,hat.png,Nocturne.mp3,lake.mp3,drain.mp3} public/
fi
python3 shaders.py
bash compile-core
bash bake
bash tests
python3 release.py dist --extract
node qa/embed.cjs
