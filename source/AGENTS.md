# CartRack development
Keep device operations separate from UI and catalog code. Default to fixtures. Keep the passive probe free of protocol traffic. Run sh scripts/test.sh from the repository root after probe changes. Preserve POSIX sh compatibility and Unix endings.
Document hardware, OS revision, cable and observed results in HARDWARE.md. Mark simulated evidence separately. Update TASKS.md as milestones pass.
Keep private device images, logs, keys and third-party firmware out of source control and release archives. Review upstream licenses before copying code. Require explicit operator confirmation for writes. Never silently fall back to a more invasive transport.
