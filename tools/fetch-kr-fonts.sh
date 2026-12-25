#!/bin/bash
# Unmodified OFL fonts are vendored. Verify exact publisher bytes; fail closed.
set -euo pipefail
cd "$(dirname "$0")/../assets/fonts"
sha256sum -c <<'HASHES'
f13a49c0815d254ac15e392953a0b056613dec08ceb378e54eeed14c4fda9a54  RIDIBatang.otf
76f45ef4a6bcff344c837c95a7dcc26e017e38b5846d5ae0cdcb5b86be2e2d31  NanumGothic-Regular.ttf
HASHES
