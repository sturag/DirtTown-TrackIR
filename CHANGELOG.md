# Changelog

## 0.8.0-staging.2 – Staging5 beta
- Use native Windows x64 MSVC for the planned release build.
- Fix MSVC ImGui include path and Linux GNU cross-build Fortify references.
- No new camera or controller behavior; prior MSVC builds were tested on the matching game branch.
- Shared-camera conflict remains unresolved; multiplayer is not supported.
- Final release artifacts require validation before publication.

## 0.8.0-staging.1 – Staging5 beta
- Separate Staging5 build `d92831bb5c11` (Steam 27700264), requires Mod Loader 4.1.7.
- Settings menu stays available if the camera hook is refused; tracking remains disabled.
- Tested by Peter in-game on the exact Staging5 build. The shared-camera conflict remains unresolved.

## 0.7.1 – Public
- Stable release for Public build `8bc760ee0dcf` (Steam 27535554).
- Adjustable upward and sideways displacement limits, 15 cm default and 40 cm maximum.
- Retains five-axis tracking, mouse-operated settings, DirectInput button learning and local settings persistence.
- Known limitation: camera hook can be refused if another mod reserves the same call.
