# Proofing Chamber 2

A smart, temperature-controlled proofing chamber project.

## Repository Structure

- firmware/ — ESP32 firmware (PlatformIO)
- hardware/ — KiCad design and vendor references
  - proofingChamber.kicad_* — schematic, PCB and project files
  - third_party/ — external symbols, footprints and 3D models
  - proofingChamber-backups/ — local KiCad backups (git-ignored)

Note: `firmware/src/Timezones.h` is generated at build time and is not tracked.
The generator reads `firmware/tools/posix_tz_db/zones.json`, which is a git
submodule; initialize it before the first build.

## Quick Start

### Firmware

1. Install PlatformIO (VS Code extension or CLI)
2. Fetch the timezone data submodule (required for the generated header):
3. Build from the firmware folder:

```
git submodule update --init --recursive
cd firmware
pio run
```

### Hardware Vendor References

If the repository was cloned without submodules, fetch them:

```
git submodule update --init --recursive
```

## Detailed Docs

- See firmware details in firmware/README.md
- Hardware-specific docs live under hardware/ (or board project folders)
