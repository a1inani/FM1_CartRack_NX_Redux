# Hardware and evidence

| Setup | Observations |
| --- | --- |
| TrimUI Brick Pro, KNULLI Scarab, USB-C host | Shelf, buttons, favorites, downloads, MIDI discovery, backup, install and restore exercised across development builds. Exact OS revision and cable model were not recorded. |
| TrimUI Brick Pro, NX Redux `tg5040` | Pak package targets this NextUI-compatible platform. No physical-device test has been recorded. |
| Original orange FM-1, M-Bootloader 2.4 | InfeKt displayed 1.19.8. Two reads matched and a later independent 1 MiB dump matched the CartRack image by SHA-256. |
| Black FM-1, M-Bootloader 2.4 | LOOM-8 initially running. An early installer stopped. A later transfer of Felucca completed and the synth rebooted and played. The tester reported an exact comparison and a successful session restore after saving edits. |
| White FM-1 | ChoralRoot running, ID FM-1_920. Bootloader status unconfirmed. No normal-boot write verified. |
| Second orange FM-1 | SHRUB reported FM-1_901, which the catalog mapped to DUELL. Do not infer firmware from a numeric ID alone. |
| FRASIL | Tester reported downloading and flashing FRASIL on a pre-0.14 build. Specific unit and package version unrecorded. |
| Standard Brick and Anbernic RG models | Untested. No portability claim. |

## Simulation only

0.13.0 introduced optional saving before restore. Both choices were tested against simulated devices. 0.14.0 adds the normal-boot package check, USB restart and updater transfer. The tests cover classic MIDI requests via sockets, ID change, missing updater and a synthetic Linux USB tree. Neither timing nor electrical behavior is proven on hardware. No normal-boot install result has been recorded.

## Limits

The M-Bootloader route expects 2.4 or a 2.4 build suffix, 1 MiB and a usable unit fingerprint. Recognized chip codes are 0x856014 and 0xB36014. Old-only packages are blocked on the latter. Restore checks the original unit, boot and key regions. It does not migrate a session to a new unit. Normal boot cannot read those chip or unit details. An unexpected USB name, package layout or updater can stop the transfer. A device may remain in its updater after an interruption.
