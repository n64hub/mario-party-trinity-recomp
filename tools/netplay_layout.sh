#!/usr/bin/env bash
# The guests' netplay code fills MP3's engine's netplay hooks (src/online.cpp): the guests' own copies of the engine's
# netplay are left out of the link (tools/build.sh, tools/build_windows.sh), so their calls reach MP3's. That is only
# safe while the structs they fill are laid out alike in all three games' engines: mp_netplay::Hooks and Option
# (src/netplay/engine_native.h), netplay::Range and NoiseRange (src/netplay/digest.h). Run from the copy's root; it
# says what differs, and fails, when a game pins an engine whose layout is not MP3's (that game's engine pin is behind
# or ahead of MP3's: move the pins together).
set -euo pipefail
cd "$(dirname "$0")/.."
blocks() { # <engine dir>: the structs as their engine has them, without comments or blank lines
    local e=$1/src/netplay
    { awk '/^struct (Hooks|Option) \{/, /^\};/' $e/engine_native.h
      awk '/^struct (Range|NoiseRange) \{/, /^\};/' $e/digest.h
    } | sed 's|[[:space:]]*//.*||' | grep -v '^[[:space:]]*$'
}
commit() { git -C "$1" rev-parse --short HEAD 2> /dev/null || echo "?"; }
mp3_engine=lib/mario-party-3-recomp/lib/mario-party-engine
mp3=$(blocks $mp3_engine)
echo "$mp3" | grep -q '^struct Hooks' || { echo "netplay_layout.sh: no Hooks in MP3's engine"; exit 1; }
bad=0
for game in mario-party-2-recomp:MP2 mario-party-recomp:MP1; do
    dir=lib/${game%%:*}/lib/mario-party-engine name=${game#*:}
    if ! diff <(echo "$mp3") <(blocks $dir) > /dev/null; then
        echo "$name's engine ($(commit $dir)) lays out the netplay hooks unlike MP3's ($(commit $mp3_engine)):" \
            "< MP3's, > $name's"
        diff <(echo "$mp3") <(blocks $dir) || true
        bad=1
    fi
done
[ $bad = 1 ] || echo "netplay_layout.sh: the three engines lay out the netplay hooks alike"
exit $bad
