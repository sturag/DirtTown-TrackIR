# Changelog

## 0.7.2 – Public
- Use native Windows x64 MSVC for the planned release build.
- Fix MSVC ImGui include path and Linux GNU cross-build Fortify references.
- No new camera or controller behavior; prior MSVC builds were tested on the matching game branch.
- Shared-camera conflict remains unresolved; multiplayer is not supported.
- Final release artifacts require validation before publication.

## 0.7.1 – Public
- Stable release for Public build `8bc760ee0dcf` (Steam 27535554).
- Adjustable upward and sideways displacement limits, 15 cm default and 40 cm maximum.
- Retains five-axis tracking, mouse-operated settings, DirectInput button learning and local settings persistence.
- Known limitation: camera hook can be refused if another mod reserves the same call.
