#!/bin/bash
# Original, unmodified OFL fonts with exact SHA256. No fonts are fetched at runtime.
set -euo pipefail
cd "$(dirname "$0")/../assets/fonts"
fetch() {
 local name="$1" hash="$2" url="$3"
 if [ ! -f "$name" ] || ! printf '%s  %s\n' "$hash" "$name" | sha256sum -c --status; then
  curl --fail --location --retry 2 --max-time 120 "$url" -o "$name.part"
  printf '%s  %s\n' "$hash" "$name.part" | sha256sum -c -
  mv "$name.part" "$name"
 fi
 printf '%s  %s\n' "$hash" "$name" | sha256sum -c -
}
fetch RIDIBatang.otf f13a49c0815d254ac15e392953a0b056613dec08ceb378e54eeed14c4fda9a54  'https://ridicorp.com/wp-content/themes/ridicorp/css/font/RIDIBatang.otf'
fetch NanumGothic-Regular.ttf 76f45ef4a6bcff344c837c95a7dcc26e017e38b5846d5ae0cdcb5b86be2e2d31  'https://raw.githubusercontent.com/google/fonts/133ccbee9a8b408eb71f31a36ccb9116f5c695ad/ofl/nanumgothic/NanumGothic-Regular.ttf'
