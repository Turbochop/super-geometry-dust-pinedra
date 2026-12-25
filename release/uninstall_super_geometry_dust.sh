#!/bin/sh
set -eu

question='Remove Super Geometry Dust and its shortcuts? Scores, settings, controller mappings and backups will be kept.'
confirm() {
    if [ -t 0 ] && [ -t 1 ] && command -v dialog >/dev/null 2>&1; then
        dialog --clear --title 'Super Geometry Dust' --defaultno --yesno "$question" 10 54
    else
        printf '%s\n%s' "$question" 'Type yes to uninstall [No] '
        IFS= read -r answer && [ "$answer" = yes ]
    fi
}
if ! confirm; then
    printf '\n%s\n' 'Cancelled. Nothing removed.'
    exit 0
fi
# The release builder appends storage.py so this also works on older installs.
exec python3 -B "$(dirname "$0")/sgd-pinedra/storage.py" --uninstall
