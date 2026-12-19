# Build and test

Use Linux x86-64 with a C compiler, SDL2 runtime, Python 3, ziglang 0.13.0, GNU coreutils, binutils and shasum. The production target is aarch64-linux-gnu with glibc 2.17 baseline. The handheld supplies SDL2 and libcurl. Run from the repository root in a clean checkout, away from real device data.

```sh
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install ziglang==0.13.0
sh scripts/test.sh
sh scripts/package.sh
```

The first script runs SDL with the dummy video driver, generates temporary screens and synthetic saves, builds ports/cartrack/cartrack-arm64, then tests port selection, inspection, logical package conversion, install, restore and reinstall. No physical instrument is required. Keep the printed temporary directory local. Tests use the bundled 485-entry fixture.

The second script stages an explicit list of files and emits KNULLI and NX Redux `tg5040` ZIPs with SHA-256 companions in dist. NX Redux uses the NextUI-compatible Pak layout. The KNULLI archive includes an internal checksum manifest for its updater. Always build before packaging. Never create a release by zipping a live port.

The NX Redux Pak includes `nx-redux/cacert.pem` for TLS verification. It is an unmodified Mozilla root bundle from certifi; see NOTICE.md for its source and license. Update it periodically using a verified upstream revision.

## Source map

- main.c includes the application headers. pages.h and ui.h handle navigation and rendering. See [page registration](../source/PAGES.md).
- library.h and passports.h manage package files and metadata. manifest.py derives a manifest from cached Hub JSON. Update the catalog, manifest and fixture expectations together.
- device.h is passive. midi.h handles explicit queries. vault.h handles the M-Bootloader reader. install.h and normal.h manage transfer states. cassette.h prepares a same-unit restore.
- When bumping the version update source/main.c, Update-CartRack.command, docs/START.txt, README and CHANGELOG. Regenerate screenshots from the printed test directory. Check both a fresh copy and an upgrade before publishing.
