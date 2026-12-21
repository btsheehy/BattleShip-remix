#!/usr/bin/env bash
# Usage: vs.sh <fkinds> <input_script> <name> [frames]
#   fkinds: comma list of up to 4 port fkinds (decimal), P1 human, the rest CPU (e.g. 0,8 or 0,8,6)
#   input_script: SSB64_INPUT_SCRIPT file (inputs/none.txt for no input)
#   name: output folder under build/agent-shots/vs/
# Env passed through: SHOTS (frame list, default 600,900,...), SSB64_VS_STAGE, SSB64_VS_ITEMS,
# SSB64_REMIX_FORCE_ITEM, SSB64_REMIX_FORCE_ITEM_AT_P1, SSB64_REMIX_ITEM_LOG, SSB64_DUMP_FILE_ID.
set -u
command -v timeout >/dev/null || PATH="$(builtin cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/compat:$PATH"
HERE="$(builtin cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(builtin cd "$HERE/../../../.." && pwd)"
dir="$ROOT/build/agent-shots/vs/$3"
mkdir -p "$dir"
input="$(builtin cd "$(dirname "$2")" && pwd)/$(basename "$2")"
rm -f "$dir"/frame_*.png "$dir/latest.png" "$dir/peek.json"
. "$HERE/peek_run.sh"
peek_run_begin "$dir" "$3" vs.sh "$1" "$2" "$3" "${4:-2200}"
peek_run_watch
builtin cd "$ROOT/build" || exit 2
frames=${4:-2200}
SSB64_START_SCENE=22 SSB64_VS_FKINDS=$1 SSB64_INPUT_SCRIPT=$input SSB64_MAX_FRAMES=$frames \
  SSB64_LOG_PATH=$dir/ssb64.log SSB64_SAVE_PATH=$dir/save.bin SSB64_AUDIO_DUMP_PATH=$dir/audio.wav SSB64_AUDIO_DUMP_SECONDS=${AUDIO_SECONDS:-16} SSB64_SCREENSHOT_FRAMES=${SHOTS:-600,900,1200,1500,1800,2100} SSB64_SCREENSHOT_EVERY=${SHOT_EVERY:-0} SSB64_SCREENSHOT_DIR=$dir \
  timeout "${VS_TIMEOUT:-300}" ./BattleShip-Remix >"$dir/stdout.log" 2>&1
rc=$?
peek_run_stop_watch
peek_run_end "$rc"
flake=$(grep -c "nextDrawable" "$dir/stdout.log" 2>/dev/null)
echo "vs=$3 rc=$rc shots=$(ls "$dir"/*.png 2>/dev/null | wc -l | tr -d ' ') metal_flake=${flake:-0}"
