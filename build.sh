#!/bin/bash
# Usage : ./build.sh          compilation normale
#         ./build.sh debug    symboles gdb + logs détaillés sur le chargement
set -e
cd "$(dirname "$0")"

FLAGS="-O2"
case "$1" in
  "") ;;
  debug) FLAGS="-g3 -O0 -DDEBUG" ;;
  *) echo "Usage : $0 [debug]" >&2; exit 1 ;;
esac

set -x
gcc $FLAGS -Iheaders ./src/enw.c ./src/image_manager.c ./src/ui.c ./src/event_handler.c ./src/hyprland.c -Wextra -Wall -lraylib -lGL -lm -ldl -lrt -lX11 -o circlePaper
