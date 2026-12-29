#!/usr/bin/env bash
# Starts the program of an unpacked package as mpvx does, with nothing but bash: whether this system has the
# libraries that it needs. Usage: tests/start-check.sh <folder of the package>
set -euo pipefail
program=$1/bin/mpvx-gdrive
home=$(mktemp -d)
trap 'rm -rf "$home"' EXIT
mkdir "$home/state" "$home/cache" "$home/run"

if ldd "$program" 2>&1 | grep 'not found'; then exit 1; fi
export LD_BIND_NOW=1  # look up every function now, not when it is first called
coproc plugin { exec "$program"; }
pid=$plugin_PID
exec {from}<&"${plugin[0]}" {to}>&"${plugin[1]}"

# The plugin may ask for something first, so the answer is found by its ID.
answer() {
    local line
    while IFS= read -r -t 20 line <&"$from"; do
        if [[ $line == *"\"id\":$1"* && $line != *'"method"'* ]]; then
            [[ $line == *'"result"'* ]] && return 0
            echo "refused: $line"
            return 1
        fi
    done
    echo "no answer to message $1"
    return 1
}
echo '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocol":1,"host":{"name":"mpvx","version":"0.1.0","platform":"linux"},"instance":"1","paths":{"state":"'"$home/state"'","cache":"'"$home/cache"'","run":"'"$home/run"'"},"permissions":[],"settings":{},"folders":[]}}' >&"$to"
answer 1
echo '{"jsonrpc":"2.0","id":2,"method":"shutdown","params":{}}' >&"$to"
answer 2
wait "$pid"
echo "starts, answers and stops on $(. /etc/os-release && echo "$PRETTY_NAME")"
