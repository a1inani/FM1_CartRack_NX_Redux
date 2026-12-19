#!/bin/sh
set -eu
PAK_DIR=$(CDPATH= cd "$(dirname "$0")" && pwd -P)
cd "$PAK_DIR"
case "${USERDATA_PATH:-}" in
    /*) ;;
    *) echo 'NX Redux did not provide an absolute USERDATA_PATH'; exit 1;;
esac
case "${LOGS_PATH:-}" in
    /*) ;;
    *) echo 'NX Redux did not provide an absolute LOGS_PATH'; exit 1;;
esac
mkdir -p "$USERDATA_PATH" "$LOGS_PATH"
exec > "$LOGS_PATH/CartRack.txt" 2>&1
uname -smr
if [ ! -s "$PAK_DIR/cacert.pem" ]; then
    echo "Missing or empty CA bundle: $PAK_DIR/cacert.pem"
    exit 1
fi
SSL_CERT_FILE="$PAK_DIR/cacert.pem"
export SSL_CERT_FILE
CARTRACK_ASSETS=$PAK_DIR
export CARTRACK_ASSETS
parent=$USERDATA_PATH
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
chmod +x "$PAK_DIR/cartrack-arm64" || :
cd "$data"
mkdir -p vault packages inbox
exec "$PAK_DIR/cartrack-arm64"
