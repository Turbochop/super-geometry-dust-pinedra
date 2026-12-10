#!/bin/sh
cd "$(dirname "$0")" || exit 1
game_dir=$PWD
export LD_LIBRARY_PATH="$game_dir/lib:/media/fat/pinedra/lib"
# Pinedra's SDL2 after release 20261127 takes the audio buffer from PND_AUDIO_MS
# (below): it is then used before the patched copy the installer made for
# release 20261127, also when Pinedra was updated after the game's install.
if grep -q PND_AUDIO_MS /media/fat/pinedra/lib/libSDL2-2.0.so.0 2>/dev/null; then
    export LD_LIBRARY_PATH="/media/fat/pinedra/lib:$game_dir/lib"
fi
export SDL_VIDEODRIVER=pinedra
export LD_BIND_NOW=1
# Load the user's normal display settings for this third-party entry.
[ ! -r /media/fat/pinedra/settings.sh ] || . /media/fat/pinedra/settings.sh super-geometry-dust
# Pinedra driver 0.5.61 and later: a window without alpha, as on the Pandora's
# RGB565 screen (blending by destination alpha takes 1).
export PND_ALPHA_BITS="${PND_ALPHA_BITS-0}"
# 96 ms of sound queued, as the installer's patched copy of release 20261127's
# SDL2 has it (the game mixes in bursts and is heard with gaps at 32 ms).
export PND_AUDIO_MS="${PND_AUDIO_MS-96}"
cd "$game_dir" || exit 1

if [ ! -f smoke.request ]; then
    exec ./SuperGeometryDust-pinedra >> game.log 2>&1
fi

read -r smoke_mode < smoke.request
rm -f smoke.request
case "$smoke_mode" in
    0|1|2|3) ;;
    *) smoke_mode=0 ;;
esac
smoke_prefix="smoke-$smoke_mode"
smoke_log="$smoke_prefix.running"
: > "$smoke_log"
SGD_SMOKE=1 SGD_SMOKE_MODE="$smoke_mode" PND_SPLASH=0 \
    timeout -k 3 30 ./SuperGeometryDust-pinedra >> "$smoke_log" 2>&1 &
game=$!
(
    for position in 1 2 3 4 5 6 7 8; do
        sleep 2
        kill -0 "$game" 2>/dev/null || exit 0
        python3 /media/fat/pinedra/pinedra_shot.py - "$game_dir/$smoke_prefix-$position.png" 2>> "$smoke_log"
    done
) &
capture=$!
wait "$game"
status=$?
kill "$capture" 2>/dev/null || true
wait "$capture" 2>/dev/null || true
printf 'SGD_SMOKE_EXIT=%s\n' "$status" >> "$smoke_log"
mv -f "$smoke_log" "$smoke_prefix.log"
# The status is recorded above. Return to the menu after a diagnostic run.
exit 0
