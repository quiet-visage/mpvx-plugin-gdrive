#!/usr/bin/env bash
# Opens mpvx with this plugin in a profile of its own (build/try), so that your settings, library and accounts
# in mpvx aren't touched. Only the keyring is shared: removing an account here also deletes its sign-in for
# the plugin in your own mpvx, if the same account is there.
#   ./try.sh [file]     open mpvx: the one from $MPVX, else ../mpvx/build/dev-debug/mpvx
#   ./try.sh --reset    forget the profile first
set -euo pipefail
root=$(cd "$(dirname "$0")" && pwd)
mpvx=${MPVX:-$root/../mpvx/build/dev-debug/mpvx}
package=$root/build/dev/package
profile=$root/build/try
[ -x "$mpvx" ] || { echo "There is no mpvx at $mpvx. Set MPVX to its path."; exit 1; }
[ -x "$package/bin/mpvx-gdrive" ] || { echo "Build the plugin first: cmake --preset dev && cmake --build --preset dev -j2"; exit 1; }
if [ "${1:-}" = --reset ]; then rm -rf "$root/build/try"; shift; fi
# Everything else in these folders stays visible: browsers' profiles, default programs, fonts.
link() {
    mkdir -p "$profile/$2/mpvx"
    [ -d "$1" ] || return 0
    find "$1" -mindepth 1 -maxdepth 1 ! -name mpvx -print0 | while IFS= read -r -d '' f; do
        [ -e "$profile/$2/${f##*/}" ] || ln -sfn "$f" "$profile/$2/${f##*/}"
    done
}
link "${XDG_CONFIG_HOME:-$HOME/.config}" config
link "${XDG_DATA_HOME:-$HOME/.local/share}" data
link "${XDG_STATE_HOME:-$HOME/.local/state}" state
link "${XDG_CACHE_HOME:-$HOME/.cache}" cache
export XDG_CONFIG_HOME=$profile/config XDG_DATA_HOME=$profile/data XDG_STATE_HOME=$profile/state XDG_CACHE_HOME=$profile/cache
exec "$mpvx" --plugin-dev "$package" "$@"
