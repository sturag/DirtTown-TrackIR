# Security and privacy

If Defender or another security tool flags a file, please do not bypass the warning or disable protection. False positives are possible, but a detection must be investigated rather than assumed harmless.

Report the mod version, file name, SHA-256, exact detection name, security tool version and game/loader builds. Include only relevant, redacted log lines. The mod reads head pose and controller inputs locally, writes camera data inside its own game process, and stores local configuration. The source does not contain a network client or telemetry feature. Logs may contain sample pose data, controller IDs or paths; inspect them before sharing.

- [Microsoft file submission](https://www.microsoft.com/wdsi/filesubmission) for review of flagged binaries.
- [Nexus Mods support](mailto:support@nexusmods.com) for quarantined files and review.
- Review the source and build instructions in BUILDING.md before building.

A successful build, hash match or absence of detection is not by itself a security guarantee. Do not publish sensitive private details in public issues.
