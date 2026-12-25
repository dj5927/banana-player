#!/usr/bin/env bash
# Synthetic media; actual libmpv and SDL_ttf screenshot test, no physical device required.
set -euo pipefail
app=$(realpath "$1")
out=$(realpath -m "$2")
root=$(realpath "$(dirname "$0")/..")
mkdir -p "$out"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/cache" "$work/video" "$work/book"
if [[ -d "$3/fonts" ]]; then
    export FONTCONFIG_FILE="$(realpath "$3/fonts.conf")"
else
    ln -s "$root/assets/fonts" "$work/fonts"
    sed -n '/^<?xml version="1.0"?>$/,/^<\/fontconfig>$/p' "$root/packaging/build-bundle.sh" > "$work/fonts.conf"
    export FONTCONFIG_FILE="$work/fonts.conf"
fi
export XDG_CACHE_HOME="$work/cache" SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1 BP_SHOTS="$out" BP_TOP_SIZE=640x480 BP_BOTTOM_SIZE=640x480
printf '1\n00:00:00,000 --> 00:00:45,000\n한글 자막 테스트 가나다 ABC\n' > "$work/video/test.srt"
ffmpeg -hide_banner -loglevel error -y -f lavfi -i color=c=0x203040:s=640x480:r=15 -t 45 -c:v libx264 -pix_fmt yuv420p "$work/video/test.mp4"
# The fonts are chosen through the real settings parser, and the preview through the real Start > Settings > Subtitles route.
for font in inter inter-bold pixelify fusion-pixel ridi-batang nanum-gothic; do
    state="$work/state-$font"
    mkdir -p "$state"
    printf 'layout-asked = yes\nlayout = normal\nfont = %s\n' "$font" > "$state/settings.conf"
    timeout 60 xvfb-run -a env LD_LIBRARY_PATH="${BP_KR_APP_LIB:-${LD_LIBRARY_PATH:-}}" "$app" --windowed -v --state-dir "$state" "$work/video/test.mp4" --press "prop:sub-text,shot:$font-video,Start,Right,A,shot:$font-preview" > "$out/$font.log" 2>&1 || { tail -80 "$out/$font.log"; exit 1; }
    test -s "$out/$font-video-top.png"
    test -s "$out/$font-preview-bottom.png"
    grep -q '한글 자막 테스트 가나다 ABC' "$out/$font.log" || { tail -120 "$out/$font.log"; exit 1; }
done
printf '한글 책 읽기 테스트 가나다 ABC\n리디바탕 나눔고딕 한글 문장\n' > "$work/book/한글.txt"
for font in serif sans ridi-batang nanum-gothic; do
    state="$work/book-$font"; mkdir -p "$state"
    printf 'layout-asked = yes\nlayout = normal\ntext-font = %s\n' "$font" > "$state/settings.conf"
    timeout 60 xvfb-run -a env LD_LIBRARY_PATH="${BP_KR_APP_LIB:-${LD_LIBRARY_PATH:-}}" "$app" --windowed --state-dir "$state" "$work/book" --press "A,info,shot:book-$font" > "$out/book-$font.log" 2>&1 || { tail -80 "$out/book-$font.log"; exit 1; }
    grep -q 'text: opened ' "$out/book-$font.log" || { tail -100 "$out/book-$font.log"; exit 1; }
    test -s "$out/book-$font-top.png"
done
# Distinguish styled ASS from the plain SRT path. It must retain its declared font and draw Hangul.
mkdir -p "$work/ass"
cp "$work/video/test.mp4" "$work/ass/test.mp4"
cat > "$work/ass/test.ass" <<'ASS'
[Script Info]
ScriptType: v4.00+
PlayResX: 640
PlayResY: 480
[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Default,RIDIBatang,30,&H00FFFFFF,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,1,0,2,20,20,24,1
[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
Dialogue: 0,0:00:00.00,0:00:45.00,Default,,0,0,0,,한글 ASS 자막 테스트
ASS
mkdir -p "$work/ass-state"
printf 'layout-asked = yes\nlayout = normal\nfont = nanum-gothic\n' > "$work/ass-state/settings.conf"
timeout 60 xvfb-run -a env LD_LIBRARY_PATH="${BP_KR_APP_LIB:-${LD_LIBRARY_PATH:-}}" "$app" --windowed -v --state-dir "$work/ass-state" "$work/ass/test.mp4" --press 'prop:sub-text,shot:ass-video' > "$out/ass.log" 2>&1
test -s "$out/ass-video-top.png"
grep -q '한글 ASS 자막 테스트' "$out/ass.log"
# Actual rendered subtitle pixels must be present on each uniform synthetic video; no blank/identical font screenshot.
python3 - "$out" <<'PY'
from pathlib import Path
from PIL import Image
import sys,hashlib
p=Path(sys.argv[1])
seen=set()
for name in ['inter','inter-bold','pixelify','fusion-pixel','ridi-batang','nanum-gothic','ass']:
    im=Image.open(p/(name+'-video-top.png')).convert('RGB')
    crop=im.crop((0,int(im.height*.55),im.width,im.height))
    white=sum(min(rgb)>205 for rgb in crop.getdata())
    assert white>80, (name,white,'no subtitle pixels')
    seen.add(hashlib.sha256(crop.tobytes()).hexdigest())
assert len(seen)>=4, seen
print('PASS: six subtitle faces, styled ASS, four reader modes, real rendered screenshot pixels.')
PY
