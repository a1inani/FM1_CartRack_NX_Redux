# Testing and feedback

Start with the [first test](docs/GUIDE.md#first-test). There is no need to risk a firmware write to submit useful feedback. If something fails mid-transfer, report what already happened. Do not reproduce a potentially damaging operation for a report.

Use the issue template. Include the handheld model, OS revision, CartRack version, cable and port. For a synth issue, distinguish the firmware running before the operation from the target package. State which route you selected, the last message and whether the instrument restarted. Flag simulated results.

## Keep music and identifiers private

Never attach flash images, vault contents, packages, raw logs, inventory files or save folders. Redact identifiers and paths from photographs. Last-Install.txt and Last-Restore.txt can help you transcribe the status and request count. FM1-Inventory.jsonl can contain stable hashed device IDs. Keep it private.

Discuss code changes in an issue first. For local development read the build guide in the GitHub repository and source/AGENTS.md. Keep all tests on synthetic data.
