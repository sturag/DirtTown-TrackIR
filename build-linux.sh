#!/bin/sh
# Cross-build a dependency-free Windows x64 DLL with GNU GCC's Microsoft x64 ABI and GNU PE linker.
# Import-only archives are generated from stub exports; stubs are never packaged or loaded.
set -eu
cd "$(dirname "$0")"
mkdir -p .build
flags="-U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -mabi=ms -maccumulate-outgoing-args -mno-red-zone -fshort-wchar -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-ident -fno-tree-loop-distribute-patterns"
make_import() {
  lib="$1"; shift
  printf 'LIBRARY %s.dll\nEXPORTS\n' "$lib" > ".build/$lib.def"
  : > ".build/$lib.c"
  for symbol in "$@"; do
    printf ' %s\n' "$symbol" >> ".build/$lib.def"
    printf 'void %s(void){}\n' "$symbol" >> ".build/$lib.c"
  done
  gcc $flags -fno-pic -c ".build/$lib.c" -o ".build/$lib.o"
  ld -mi386pep --dll --entry 0 --out-implib ".build/$lib.a" -o ".build/$lib.dll" ".build/$lib.o" ".build/$lib.def"
}
make_import KERNEL32 GetModuleFileNameW GetModuleHandleW GetProcAddress DisableThreadLibraryCalls LoadLibraryExW FreeLibrary GetCurrentProcess GetCurrentProcessId ReadProcessMemory WriteProcessMemory GetTickCount64
make_import USER32 GetForegroundWindow GetWindowThreadProcessId
make_import ADVAPI32 RegGetValueW
mkdir -p .build/imgui
cppflags="-U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -mabi=ms -maccumulate-outgoing-args -mno-red-zone -fshort-wchar -mms-bitfields -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-ident -fno-tree-loop-distribute-patterns -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -fpie -O2 -D_WIN32 -DIMGUI_DISABLE_TIME_FUNCTIONS -DIMGUI_DISABLE_FILE_FUNCTIONS -DIMGUI_DISABLE_DEFAULT_ALLOCATORS -DTRACKIR_GNU_CRT -Icompat -Iinclude -Ithird_party/imgui-1.92.9-docking"
for source in imgui imgui_draw imgui_widgets imgui_tables; do
    g++ $cppflags '-DIMGUI_USER_CONFIG="imconfig_game.h"' -c third_party/imgui-1.92.9-docking/"$source".cpp -o .build/imgui/"$source".o
done
g++ $cppflags '-DIMGUI_USER_CONFIG="imconfig_game.h"' -c src/menu_ui.cpp -o .build/menu_ui.o
gcc $flags -D_WIN32 -Icompat -Iinclude -fpie -O2 -c src/gnu_crt.c -o .build/gnu_crt.o
gcc $flags -fpie -O2 -Wall -Wextra -Wno-cast-function-type -D_WIN32 -Icompat -Iinclude -c src/trackir.c -o .build/trackir.o
ld -mi386pep --dll --entry DllMain --subsystem windows --dynamicbase --nxcompat --enable-reloc-section -o mods/trackir/dt_trackir.dll .build/trackir.o .build/menu_ui.o .build/imgui/*.o .build/gnu_crt.o .build/KERNEL32.a .build/USER32.a .build/ADVAPI32.a
file mods/trackir/dt_trackir.dll
objdump -p mods/trackir/dt_trackir.dll > .build/pe-report.txt
