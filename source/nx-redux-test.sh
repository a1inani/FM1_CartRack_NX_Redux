#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
pak="$tmp/CartRack.pak"
mkdir -p "$pak"
cp nx-redux/launch.sh "$pak/launch.sh"
cp nx-redux/cacert.pem "$pak/cacert.pem"
cat > "$pak/cartrack-arm64" <<'EOF'
#!/bin/sh
printf '%s\n%s\n%s\n' "$PWD" "$CARTRACK_ASSETS" "$SSL_CERT_FILE" > "$CARTRACK_TEST_RESULT"
EOF
chmod +x "$pak/cartrack-arm64"
mkdir -p "$pak/vault" "$pak/packages" "$pak/inbox"
printf 'legacy state\n' > "$pak/state.txt"
USERDATA_PATH="$tmp/userdata" \
LOGS_PATH="$tmp/logs" \
CARTRACK_TEST_RESULT="$tmp/result" \
SSL_CERT_FILE="$tmp/not-the-ca-bundle" \
    sh "$pak/launch.sh"
test -f "$tmp/logs/CartRack.txt"
test -f "$tmp/userdata/cartrack/state.txt"
cmp "$pak/state.txt" "$tmp/userdata/cartrack/state.txt"
test -d "$tmp/userdata/cartrack/vault"
test -d "$tmp/userdata/cartrack/packages"
test -d "$tmp/userdata/cartrack/inbox"
sed -n '1p' "$tmp/result" | grep -Fx "$tmp/userdata/cartrack"
sed -n '2p' "$tmp/result" | grep -Fx "$pak"
sed -n '3p' "$tmp/result" | grep -Fx "$pak/cacert.pem"
rm "$pak/cacert.pem"
if USERDATA_PATH="$tmp/userdata" LOGS_PATH="$tmp/logs" \
   CARTRACK_TEST_RESULT="$tmp/result" sh "$pak/launch.sh"; then
    echo "Launcher accepted a missing CA bundle" >&2
    exit 1
fi
grep -Fq 'Missing or empty CA bundle' "$tmp/logs/CartRack.txt"
echo "PASS NX Redux Pak paths, CA bundle, logging and legacy data migration"
