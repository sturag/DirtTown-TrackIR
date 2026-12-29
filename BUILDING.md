# Building Dirt Town TrackIR – v0.8.0-staging.2

This checkout contains the mod source, the
manifest, pinned Dear ImGui sources, build scripts and simulated tests.
The original C/C++ implementation is unchanged. No precompiled DLL,
NaturalPoint SDK headers, sample projects or NPClient binaries are included.

Native Windows x64 MSVC is the preferred release build method. The previous
MSVC CI build for this branch was confirmed working in-game by Peter. The
new release package must still be checked in-game and scanned before
publication. GNU cross-builds remain an alternative and may produce different
binary hashes. A successful build or scan does not prove a binary safe.

## Windows build (native MSVC)
1. Install Visual Studio 2022 Build Tools with Desktop development with C++,
   MSVC x64 compiler/toolset and Windows SDK.
   https://visualstudio.microsoft.com/downloads/
2. Extract this source archive into a separate directory, not the live game
   directory. Inspect the sources and build scripts.
3. Open PowerShell in the extracted directory and run:

   .\Build-Windows.ps1

   The script locates VS Build Tools using vswhere, activates the x64
   developer environment, compiles the C/C++ files and links the mod.
   It writes mods\trackir\dt_trackir.dll.
4. Review the build output. If it fails, report the compiler/linker error.
5. Scan your local build with your normal security tools. If it is flagged,
   do not disable Defender or add an exclusion. Submit it to Microsoft for
   review. A local build is not a guarantee of harmlessness.
6. If you choose to test the resulting DLL, close Dirt Town, back up your
   current mod files outside the mods folder, then install the locally
   compiled DLL and the matching mod.toml together. Use singleplayer cab
   view in the supported build only. Instructions are in README.md.

## Linux GNU cross-build (alternative build and test route)
Requires x86-64 Linux, GCC/G++, GNU binutils with i386pep support, Python 3,
and standard build utilities. The original build script generates temporary
import libraries; these stubs are build artifacts only, not runtime files.

   sh build-linux.sh
   sh tests/run-linux.sh

The tests run a Linux mock host with the Microsoft x64 ABI and simulated
Windows imports. They are not a replacement for a real Dirt Town/TrackIR
Windows test. Do not install any .build artifacts in the game.

## Historical GNU binary reference (not the current MSVC build)
Version: 0.8.0-staging.1
Supported game build: Staging5 d92831bb5c11 (Steam 27700264)
Locally tested GNU beta dt_trackir.dll SHA-256:
4f6830c87ae4a7dba8c658babcc9c4eceb76ffd2f7bf5199fdc24a55ac7d6dee

This hash identifies the tested beta binary; it does not attest to safety.
Compiler versions and PE timestamps can make independent builds differ.

## Review map
src/trackir.c - loads installed NPClient64.dll from the registry, verifies
the expected interface signature, polls pose data and modifies the camera
only in the supported game process. It uses ReadProcessMemory and
WriteProcessMemory with GetCurrentProcess(), not another process.
src/joystick.h - enumerates DirectInput controllers, reads button states
and persists bindings via the loader.
src/menu_ui.cpp and src/settings_menu.h - ImGui settings, hotkeys and actions.
src/gnu_crt.c - GNU build's runtime adapters.
include/ - MIT loader SDK declarations and game ImGui configuration.
third_party/ - pinned Dear ImGui source with upstream license notices.
tests/ - simulated host, camera, menu and controller tests.

The mod itself has no network client or telemetry feature. Diagnostics
may write sample head poses, settings and controller IDs to the loader's
local modloader.log. Review logs before posting. The TrackIR software and
mod loader are separate programs.

## Security reporting and licensing
If a security tool flags a file, report which file and detection name,
the SHA-256 if available, your Windows/Defender version and the mod version.
Microsoft submissions: https://www.microsoft.com/wdsi/filesubmission

Upstream license notices are preserved in licenses/ and the bundled ImGui
source. NaturalPoint software is installed separately by the player and
subject to its own terms (https://www.trackir.com/developers/). The mod is
independent and does not imply official endorsement. Public redistribution
of original mod materials is subject to the author's chosen permissions
and applicable third-party terms.

## CI builds and packaging

GitHub Actions runs the GNU mock-host tests on Linux and the native MSVC
build on Windows. The workflow uploads a ZIP and SHA-256 checksum as
a build artifact, not as an official release. Prefer the MSVC artifact
for release after validating that exact package in the game. A successful
CI run is not proof of runtime compatibility or security.

After a successful build, use Python 3 to package the DLL for testing:

```powershell
python tools/package_release.py --toolchain msvc
```

For the Linux build, use `--toolchain gnu`. Only the mod DLL, matching
manifest, README.md, and upstream notices are packaged. Do not copy
temporary import-library stubs or other .build files to the game.
