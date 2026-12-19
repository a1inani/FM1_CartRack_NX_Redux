#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
pak="$tmp/CartRack.pak"
mkdir -p "$pak"
cp nx-redux/launch.sh "$pak/launch.sh"
cat > "$pak/cartrack-arm64" <<'EOF'
#!/bin/sh
printf '%s\n%s\n' "$PWD" "$CARTRACK_ASSETS" > "$CARTRACK_TEST_RESULT"
EOF
chmod +x "$pak/cartrack-arm64"
mkdir -p "$pak/vault" "$pak/packages" "$pak/inbox"
printf 'legacy state\n' > "$pak/state.txt"
USERDATA_PATH="$tmp/userdata" \
LOGS_PATH="$tmp/logs" \
CARTRACK_TEST_RESULT="$tmp/result" \
    sh "$pak/launch.sh"
test -f "$tmp/logs/CartRack.txt"
test -f "$tmp/userdata/cartrack/state.txt"
cmp "$pak/state.txt" "$tmp/userdata/cartrack/state.txt"
test -d "$tmp/userdata/cartrack/vault"
test -d "$tmp/userdata/cartrack/packages"
test -d "$tmp/userdata/cartrack/inbox"
sed -n '1p' "$tmp/result" | grep -Fx "$tmp/userdata/cartrack"
sed -n '2p' "$tmp/result" | grep -Fx "$pak"
echo "PASS NX Redux Pak paths, logging and legacy data migration"
