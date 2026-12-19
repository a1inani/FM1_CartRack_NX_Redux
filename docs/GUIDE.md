# CartRack field guide

## Install on NX Redux

1. Download **CartRack-0.14.0-NX-Redux-tg5040.zip** from this repository's **Releases** tab.
2. Extract the archive at the root of the NX Redux SD card. It creates `Tools/tg5040/CartRack.pak`. This Pak uses NX Redux's NextUI-compatible `tg5040` platform layout, which includes TrimUI Brick Pro.
3. Safely eject the card, start NX Redux and open **Tools → CartRack**.

CartRack stores its persistent data in NX Redux's `$USERDATA_PATH/cartrack` and its launcher log in `$LOGS_PATH/CartRack.txt`. Back up that data folder before updating. Keep `cacert.pem` inside the Pak; it provides trusted roots for HTTPS downloads. This is a standalone Pak: NX Redux resume and in-game menu integration are not provided.

## Install on KNULLI

1. Download and extract **CartRack-0.14.0-Knulli-arm64.zip**. The target is the TrimUI Brick Pro on KNULLI Scarab. Quit any running copy of CartRack.
2. On the handheld's share partition, find or create `roms/ports`. Copy **both** items inside the download's `ports` folder into it. You should have `roms/ports/CartRack.sh` and `roms/ports/cartrack/cartrack-arm64`. Keep the rest of the cartrack folder intact.
3. Safely eject the card if you removed it. Refresh the game list or restart KNULLI. Open **Ports → CartRack** and check for **v0.14.0** beside the logo.

**Updating?** Back up `saves/cartrack` first. Merge the port files and keep your saves. If upgrading a very early build, preserve any data in the old port folder. On first launch without an existing save folder, the launcher copies legacy data. Always use the Ports launcher.

### Mac shortcut over Wi-Fi

On a trusted network enable SAMBA in KNULLI's Services menu. In Finder press Command-K, enter `smb://` followed by the handheld's IP, then mount the share containing `roms`. In Terminal type `sh ` with a trailing space, drag **Update-CartRack.command** from the extracted folder into Terminal and press Return. Choose the share's existing **roms/ports** folder. Wait for the verified message. If interrupted, run the updater again before opening CartRack. Disable SAMBA when finished. This also works with a mounted card.

## First test

Leave the FM-1 unplugged. Open Discover, press Y on a listing, add it to Library from Details, then quit and relaunch. Check that the star and shelf entry remain. Try downloading a package over Wi-Fi. You can stop at the cartridge details screen.

For an optional identification check, connect one normally booted FM-1 with a USB data cable to the Brick's host port. Press Start in Library, then A in Device. Compare the reported ID with the firmware actually on the synth. IDs can be shared or misleading. B returns without installing anything.

## Getting around

| Control | Action |
| --- | --- |
| Up / Down | Move between section headings, content and available actions |
| Left / Right | Move within the active row |
| A / B | Open or confirm / back or cancel. B at the shelf asks before quitting |
| L / R from Library | Discover / Tools |
| X / Y / Select in Discover | Filters / favorite / jump 25 listings |
| X / Select / Start in Library | Shelf view / add back a cartridge / Device |

**Cartridge** means a shelf entry. **Package** means downloaded firmware. **Cassette** means an entire flash snapshot, including firmware and saved music. Removing a cartridge from the shelf is separate from deleting a file. Select can bring the cartridge back.

## Get a package

Open Discover → Details → Add to library, then choose Download. In Library open the cartridge. Install appears when the matching package is available. Check the version and developer before continuing. For a local file, put a trusted .fwsc in `saves/cartrack/inbox`, then open Tools → Packages and press X. Import alone does not make a file installable. CartRack checks the catalog identity, length and SHA-256. Those checks cannot prove a program is safe.

## Install firmware

Save any work on the synth. Keep an independent recovery copy off the handheld. Connect only one FM-1, use reliable power and leave the USB cable connected. Choose **Library → cartridge → Install**.

![Installation route choice](images/install.png)

| At the route screen | What happens |
| --- | --- |
| **X · M-Bootloader** | Enter M-Bootloader 2.4 MIDI MODE on the synth. Save first is selected. Y changes the suggested name. A saves and opens review. Right selects Without saving. |
| **A · Normal boot** | Leave the synth running normally. A requests its ID and opens review for eligible packages. No backup is made. This route is unverified on hardware. |

**At review, B cancels. Right enables writing. X then authorizes the transfer.** That confirmation covers both stages of normal boot. The synth may go blank and restart into its updater. Do not unplug, switch devices or interrupt power. Wait for the synth to finish restarting, then check the firmware and play it. A transfer completion message cannot verify a successful boot.

Normal boot requires classic M-UPGRADE support, a matching FM-1 package tagged new or any, and the Felucca loader marker. It follows the same USB port across restart. This cannot prove it is the same physical synth. There is no automatic retry, resume or fallback. See [known limitations](../source/HARDWARE.md).

## Save and restore music

Use **M-Bootloader 2.4 MIDI MODE** for both operations. Save on the synth before entering the bootloader. Unsaved edits in RAM aren't part of a cassette.

- **Save** — Open the cartridge matching your current firmware → Sessions → X. Confirm the suggested filing label and follow the prompts. Wait for two matching reads and disk verification. If unsure of the firmware, use Tools → All sessions for an unassigned cassette.
- **Check** — Y on the list checks the stored file and, when available, the unit ID. A good checksum means the file is intact. To compare the actual contents of the synth, choose Restore → Y.
- **Restore** — Pick a cassette, press Down and choose Restore on the **original FM-1**. A reviews without saving, X saves the current state first, Y compares only. An exact match needs no write. At review, Right then X replaces firmware and saved music. B cancels before the write and keeps any optional copy.
- **Organize** — Rename changes a caption. File here changes the cartridge label. Neither proves which firmware is in an image. Keep the complete `saves/cartrack` folder, including its vault and metadata, together when copying backups.

## Troubleshooting

| Symptom | Try this |
| --- | --- |
| Missing port or wrong version | Check for nested ports folders, refresh the game list and check the version on screen. |
| Download fails | Verify date, time, Wi-Fi and GitHub availability. Wi-Fi status only indicates a network link. A release asset may have moved. |
| Check clock / TLS certificates | On NX Redux, connect to Wi-Fi and use **Settings → System → Set time and date automatically**, then retry. If it still fails, check the device date and time and that `cacert.pem` is in `Tools/tg5040/CartRack.pak`. |
| No FM-1 | Check host port, power, data cable and whether the selected operation needs MIDI MODE. Device labels are manual. |
| Interrupted write or stuck updater | Keep power connected. Record the exact screen and stage. Do not repeatedly retry or switch transports. Consult the relevant firmware's recovery guidance. External recovery may be necessary. |

Reports live in `saves/cartrack`. Never attach a vault, firmware, raw report or the whole folder to a public issue. See [reporting](../CONTRIBUTING.md).
