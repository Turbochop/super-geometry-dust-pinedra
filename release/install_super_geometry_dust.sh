#!/bin/sh
set -eu

# Collection passes the SD root and its chosen game folder separately.
fat=$(CDPATH= cd "${SGD_FAT:-/media/fat}" && pwd -P)
script_dir=$(CDPATH= cd "$(dirname "$0")" && pwd -P)
bundle=$script_dir/sgd-pinedra
pinedra=$fat/pinedra
entries=$pinedra/cores.d
other=$fat/_Other
entry=$entries/super-geometry-dust.txt
shortcut=$other/'Super Geometry Dust (Pinedra).mgl'

fail() {
    printf 'Super Geometry Dust setup error\n%s\n' "$*" >&2
    exit 1
}

matches_sha256() {
    digest=$(sha256sum "$2") && [ "${digest%% *}" = "$1" ]
}

assert_game_closed() {
    for proc in /proc/[0-9]*/exe; do
        running=$(readlink "$proc" 2>/dev/null) || continue
        case $running in
            */SuperGeometryDust-pinedra)
                if [ "$running" = "$game/SuperGeometryDust-pinedra" ] ||
                    [ "$(readlink "${proc%/exe}/cwd" 2>/dev/null)" = "$game" ]; then
                    fail 'Quit Super Geometry Dust and run setup again.'
                fi ;;
        esac
    done
}

printf '%s\n' 'Super Geometry Dust for Pinedra'
for file in 'config/Pinedra Collection.rbf' pinedrad.sh lib/libGL.so.1 \
    lib/libSDL-1.2.so.0 lib/libSDL_mixer-1.2.so.0 lib/libSDL2-2.0.so.0 \
    lib/libSDL2_mixer-2.0.so.0; do
    [ -s "$pinedra/$file" ] ||
        fail "Install Pinedra Collection release 20261127 or newer first. Missing $file."
done
release=$(sed -n '1p' "$pinedra/VERSION" 2>/dev/null | tr -d '\r')
case "$release" in
    [0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9])
        [ "$release" -ge 20261127 ] ||
            fail "Pinedra release $release is installed. Update to 20261127 or newer first."
        ;;
esac
for command in python3 sha256sum; do
    command -v "$command" >/dev/null 2>&1 || fail "MiSTer Linux is missing $command."
done
for file in supergeometrydust.pnd extract_pnd.py patch_game.py convert_music.py storage.py \
    patch_pinedra_audio.py run.sh super-geometry-dust.txt 'Super Geometry Dust (Pinedra).mgl' \
    lib/libsgd-pinedra.so lib/libpng12.so.0 lib/libpng12-LICENSE.txt; do
    [ -s "$bundle/$file" ] || fail "Extract the full ZIP to the SD card. Missing Scripts/sgd-pinedra/$file."
done
game=$(SGD_FAT="$fat" python3 -B "$bundle/storage.py" --path)
games=${game%/*}
assert_game_closed
mkdir -p "$games" "$entries" "$other"
lock=$games/.sgd-install.lock
mkdir "$lock" 2>/dev/null || fail "Setup is already running or $lock could not be created."
work= backup= entry_stage= shortcut_stage=
replacing=0
installed=0

restore_entry() {
    [ ! -e "$1" ] || return 0
    if [ -f "$backup/$3" ]; then
        cp -p "$backup/$3" "$1" && mv -f "$1" "$2"
    else
        rm -f "$2"
    fi
}

finish() {
    status=$?
    trap - EXIT HUP INT TERM
    if [ "$replacing" -eq 1 ] && [ "$installed" -eq 0 ]; then
        restored=1
        restore_entry "$shortcut_stage" "$shortcut" shortcut.mgl || restored=0
        restore_entry "$entry_stage" "$entry" core-entry.txt || restored=0
        if [ ! -d "$new_game" ]; then
            mv "$game" "$new_game" || restored=0
        fi
        if [ -d "$backup/game" ]; then
            mv "$backup/game" "$game" || restored=0
        fi
        if [ "$restored" -eq 0 ]; then
            printf 'Rollback needs attention. Recovery files are in %s and %s.\n' "$backup" "$work" >&2
            rmdir "$lock" || true
            exit 1
        fi
    fi
    [ -z "$entry_stage" ] || rm -f "$entry_stage"
    [ -z "$shortcut_stage" ] || rm -f "$shortcut_stage"
    [ -z "$work" ] || rm -rf "$work"
    if [ "$installed" -eq 0 ]; then
        [ -z "$backup" ] || rm -rf "$backup"
        printf '%s\n' 'Setup did not finish. Check the error above and run setup again.' >&2
    fi
    rmdir "$lock"
    exit "$status"
}
trap finish EXIT
trap 'exit 1' HUP INT TERM

work=$(mktemp -d "$games/.sgd-install.XXXXXX")
new_game=$work/game
mkdir -p "$new_game/lib"

printf '%s\n' 'Extracting the original Pandora PND.'
python3 -B "$bundle/extract_pnd.py" "$bundle/supergeometrydust.pnd" "$new_game"
python3 -B "$bundle/patch_game.py" "$new_game/SuperGeometryDust" "$new_game/SuperGeometryDust-pinedra"
rm "$new_game/SuperGeometryDust"
matches_sha256 80c4179ae7b27b8e3818751f1868a4119c07b9fe3ac8e7890fd37798c068f452 \
    "$new_game/SuperGeometryDust-pinedra" || fail 'The generated game executable failed verification.'

cp "$bundle/run.sh" "$new_game/run.sh"
for file in libsgd-pinedra.so libpng12.so.0 libpng12-LICENSE.txt; do
    cp "$bundle/lib/$file" "$new_game/lib/$file"
done
chmod +x "$new_game/run.sh" "$new_game/SuperGeometryDust-pinedra"

sdl=$pinedra/lib/libSDL2-2.0.so.0
if matches_sha256 7941be62ad0c4a97a00da896403b21e5bf34aae41bd4895d933bc9079ea78275 "$sdl" &&
    [ -s "$pinedra/licenses/SDL2.txt" ]; then
    python3 -B "$bundle/patch_pinedra_audio.py" "$sdl" "$new_game/lib/libSDL2-2.0.so.0"
    cp "$pinedra/licenses/SDL2.txt" "$new_game/lib/SDL2-LICENSE.txt"
elif grep -q PND_AUDIO_MS "$sdl"; then
    printf '%s\n' 'Your Pinedra release sets the larger audio buffer itself (PND_AUDIO_MS in run.sh).'
else
    printf '%s\n' 'Using the standard audio buffer from your Pinedra release.'
fi

printf '%s\n' 'Preparing the three music tracks.'
LD_LIBRARY_PATH="$pinedra/lib" SDL_AUDIODRIVER=dummy \
    python3 -B "$bundle/convert_music.py" "$new_game" --pinedra-lib "$pinedra/lib"

LD_LIBRARY_PATH="$new_game/lib:$pinedra/lib" /lib/ld-linux-armhf.so.3 --list \
    "$new_game/SuperGeometryDust-pinedra" >/dev/null || fail 'The installed Pinedra runtime could not load the game.'

assert_game_closed
[ ! -L "$game" ] && { [ ! -e "$game" ] || [ -d "$game" ]; } || fail "Unexpected game path $game."
for path in "$entry" "$shortcut"; do
    [ ! -L "$path" ] && { [ ! -e "$path" ] || [ -f "$path" ]; } || fail "Unexpected menu entry path $path."
done

if [ -e "$game" ] || [ -e "$entry" ] || [ -e "$shortcut" ]; then
    mkdir -p "$games/backups"
    backup=$(mktemp -d "$games/backups/super-geometry-dust-$(date +%Y%m%d-%H%M%S)-XXXXXX")
    for file in config.txt highScores.txt highScores_meteor.txt highScores_scavenger.txt \
        highScores_survival.txt; do
        if [ -f "$game/$file" ]; then
            cp -p "$game/$file" "$new_game/$file"
        fi
    done
    [ ! -f "$entry" ] || cp -p "$entry" "$backup/core-entry.txt"
    [ ! -f "$shortcut" ] || cp -p "$shortcut" "$backup/shortcut.mgl"
else
    backup=$work/previous
fi

entry_stage=$(mktemp "$entries/.sgd-entry.XXXXXX")
shortcut_stage=$(mktemp "$other/.sgd-shortcut.XXXXXX")
cp "$bundle/super-geometry-dust.txt" "$entry_stage"
cp "$bundle/Super Geometry Dust (Pinedra).mgl" "$shortcut_stage"
replacing=1
[ ! -d "$game" ] || mv "$game" "$backup/game"
mv "$new_game" "$game"
mv -f "$entry_stage" "$entry"
mv -f "$shortcut_stage" "$shortcut"
installed=1

sync
printf '\nInstalled in %s.\n' "$game"
printf '%s\n' 'Open Other > Super Geometry Dust (Pinedra) to play.'
[ ! -d "$backup" ] || printf 'Previous installation saved in %s.\n' "$backup"
