# CartRack v0.14.0 · First public alpha

For TrimUI Brick Pro running KNULLI Scarab, download **CartRack-0.14.0-Knulli-arm64.zip**, extract it and merge the contents of ports into roms/ports. Launch CartRack from Ports. **CartRack-0.14.0-NX-Redux-tg5040.zip** adds a standalone NX Redux Pak for the NextUI-compatible `tg5040` platform, including Brick Pro; it has not yet been verified on physical NX Redux hardware. The source archives require a build.

## Try it

- Browse 485 FM-1 listings, filter, favorite and download available firmware.
- Organize a local shelf and save whole-instrument sessions as cassettes.
- Install with M-Bootloader 2.4 or try the experimental normal-boot path for compatible packages.

**Writing can erase music or prevent startup. Normal boot has only been simulated and makes no backup.** Use M-Bootloader 2.4 MIDI MODE for session backup and restore on the original device. Keep an independent copy of your saves. No firmware is bundled.

Earlier private builds installed Felucca and FRASIL on hardware. Same-device restore has also worked. This release adds the normal-boot USB handoff and retains the optional restore backup introduced in 0.13.0.

Feedback on controls, readability and USB discovery is welcome. Include the app and OS versions and the exact screen message. Leave private files, device IDs and raw logs out of public issues.
