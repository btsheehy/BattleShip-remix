#!/usr/bin/env bash
# Usage: scene.sh <scene> <input_script> <name> [frames] [timeout_s]
# Boots into scene <scene> (SCKind enum, decomp/src/sc/scdef.h: 9 VS mode menu, 16 VS CSS, 17 1P CSS, 18 Training CSS,
# 19/20 Bonus CSS, 24 VS results, 27 N64 logo, 52 1P game, 53 bonus stage, 54 Training, 55 Congratulations, 56 credits,
# 58 Data menu, 59 Sound Test, 61 Auto-Demo) and plays the input script. Other SSB64_* variables of the caller pass
# through (SSB64_SPGAME_STAGE, SSB64_REMIX_1P_MODE, SSB64_REMIX_PANEL, SSB64_REMIX_TOGGLES, ...).
# Env: SHOTS (frame list, default 300).
set -u
command -v timeout >/dev/null || PATH="$(builtin cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/compat:$PATH"
if [ $# -lt 3 ]; then
  echo "usage: scene.sh <scene> <input_script> <name> [frames] [timeout_s]" >&2
  exit 2
fi
HERE="$(builtin cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(builtin cd "$HERE/../../../.." && pwd)"
dir="$ROOT/build/agent-shots/vs/$3"
mkdir -p "$dir"
input="$(builtin cd "$(dirname "$2")" && pwd)/$(basename "$2")"
rm -f "$dir"/frame_*.png "$dir/latest.png" "$dir/peek.json"
. "$HERE/peek_run.sh"
peek_run_begin "$dir" "$3" scene.sh "$1" "$2" "$3" "${4:-900}"
peek_run_watch
builtin cd "$ROOT/build" || exit 2
frames=${4:-900}
limit=${5:-300}
# The open port menu saves gOpenPortMenu and the page CVars to BattleShip.cfg.json; put the file back after the run.
menu_open="${SSB64_PORT_MENU_OPEN:-}"
if [ -n "$menu_open" ] && [ -f BattleShip.cfg.json ]; then cp BattleShip.cfg.json "$dir/cfg_backup.json"; fi
SSB64_START_SCENE=$1 SSB64_INPUT_SCRIPT=$input SSB64_MAX_FRAMES=$frames \
  SSB64_LOG_PATH=$dir/ssb64.log SSB64_SAVE_PATH=$dir/save.bin SSB64_SCREENSHOT_FRAMES=${SHOTS:-300} SSB64_SCREENSHOT_EVERY=${SHOT_EVERY:-0} SSB64_SCREENSHOT_DIR=$dir \
  timeout "$limit" ./BattleShip-Remix >"$dir/stdout.log" 2>&1
rc=$?
peek_run_stop_watch
peek_run_end "$rc"
if [ -n "$menu_open" ] && [ -f "$dir/cfg_backup.json" ]; then mv "$dir/cfg_backup.json" BattleShip.cfg.json; fi
echo "scene=$1 run=$3 rc=$rc shots=$(ls "$dir"/*.png 2>/dev/null | wc -l | tr -d ' ') metal_flake=$(grep -c 'CAMetalLayer nextDrawable' "$dir/stdout.log")"
