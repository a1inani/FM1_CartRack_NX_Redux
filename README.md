# CartRack

**A pocket firmware library for the M-VAVE FM-1 synthesizer.** Browse instruments on a handheld, keep your favorites on a cartridge shelf, and save a whole synth session on a virtual cassette.

![CartRack's Library with Felucca, ChoralRoot and InfeKt cartridges](docs/images/library.png)

**v0.14.0 · Public alpha · TrimUI Brick Pro · KNULLI Scarab / NX Redux · ARM64**

Get **CartRack-0.14.0-Knulli-arm64.zip** or **CartRack-0.14.0-NX-Redux-tg5040.zip** from this repository's **Releases** tab. GitHub's automatic source downloads don't include the app. [Installation and controls](docs/GUIDE.md) · [Compatibility](source/HARDWARE.md) · [Release notes](CHANGELOG.md)

> [!WARNING]
> Installing or restoring can erase your music or leave an FM-1 unable to boot. Keep a separate verified backup. **Normal boot is experimental and creates no backup.** You can explore the library without connecting a synth.

## Start with a sound

Looking for an ambient instrument? Open **Discover**, press **X**, enable **Ambient**, then browse the results. Favorite a few, add one to **Library**, and download its package. Stop there if you just want to explore. Downloading does not flash the synth.

| Discover | Sessions |
| --- | --- |
| ![Discover list and categories](docs/images/discover.png) | ![Sunday Afternoon, a Felucca session](docs/images/sessions.png) |
| Browse 485 catalog entries or filter by category, features and favorites. | Keep multiple versions of a piece, each with its firmware and saved work. |

*Screens captured from the app with simulated data. Cartridge artwork is illustrative.*

## What works today

- **Library** opens offline. Your shelf, favorites, packages and cassettes survive app updates.
- **Discover** uses a bundled catalog snapshot. 457 listings have GitHub asset references. Downloads need Wi-Fi and a working clock. Asset availability varies.
- **M-Bootloader 2.4 MIDI MODE** supports installing, backing up and restoring on the original instrument. Earlier builds have installed Felucca and FRASIL on real hardware. Same-unit session restore has also worked on hardware.
- **Normal boot** targets compatible Felucca-family installers without requiring M-Bootloader. The two-stage transfer has passed simulation only. It cannot check the flash chip or unique unit ID.

No synth firmware ships with CartRack. The NX Redux `tg5040` Pak is packaged for TrimUI Brick Pro but has not yet been verified on hardware. Standard Brick and Anbernic support remain unverified. This independent project has no affiliation with the hardware or firmware developers.

## Help test

Start with [a five-minute test that never writes to the synth](docs/GUIDE.md#first-test). Reports about screen fit, controls, USB detection and catalog errors are useful. [Reporting guide](CONTRIBUTING.md) · [Build and test](docs/BUILD.md) · [Roadmap](source/TASKS.md)

## Credits and licensing

Firmware list: [The Firmware Hub](https://thefirmwarehub.com) — [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Selected FM-1 metadata was filtered and converted to TSV. Thanks to the firmware authors, the M-Bootloader and Felucca projects, FM1 Buddy and FM1 Flip. See [credits and component terms](NOTICE.md). No open-source license has been selected for CartRack's original code or artwork.
