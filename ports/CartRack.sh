#!/bin/sh
set -eu
umask 077
cd "$(dirname "$0")/cartrack"
exec > launch.log 2>&1
uname -smr
CARTRACK_ASSETS=$(pwd -P)
export CARTRACK_ASSETS
# Keep private images outside the replaceable port folder.
parent=${CARTRACK_SAVE_ROOT:-/userdata/saves}
case "$parent" in /*) ;; *) echo 'Save root must be absolute'; exit 1;; esac
mkdir -p "$parent"
data="$parent/cartrack"
if [ ! -e "$data" ]; then
    stage=$(mktemp -d "$parent/.cartrack-XXXXXX")
    for part in state.txt vault packages inbox; do
        if [ -e "$part" ]; then
            echo "Copying legacy $part"
            cp -R "$part" "$stage/"
        fi
    done
    [ ! -e "$data" ] || exit 1
    mv "$stage" "$data"
fi
chmod +x ./cartrack-arm64 || :
cd "$data"
mkdir -p vault packages inbox
exec "$CARTRACK_ASSETS/cartrack-arm64"
