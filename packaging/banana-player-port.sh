#!/bin/bash
# Banana Player on BananaOS's Ports shelf: roms/ports/바나나플레이어.sh, beside the BananaPlayer_kr folder (the same
# folder the Store installs). The launcher is the folder's own.
exec "$(cd "$(dirname "$0")" && pwd)/BananaPlayer_kr/launch.sh" "$@"
