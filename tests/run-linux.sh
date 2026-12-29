#!/bin/sh
# Run after build-linux.sh. Tests the actual packaged PE through mock Win32 imports.
set -eu
cd "$(dirname "$0")/.."
g++ -mms-bitfields -fshort-wchar -Wno-invalid-offset -Ithird_party/imgui-1.92.9-docking tests/layout_offsets.cpp -o .build/offsets
.build/offsets > .build/layout_offsets.h
python3 - <<'PY'
import subprocess,struct
from pathlib import Path
p=Path('mods/trackir/dt_trackir.dll')
buf=p.read_bytes()
offset=struct.unpack_from('<I',buf,0x3c)[0]
base=struct.unpack_from('<Q',buf,offset+24+24)[0]
names={'guiInit':'TrackGuiRuntimeInit','create':'_ZN5ImGui13CreateContextEP11ImFontAtlas','setAlloc':'_ZN5ImGui21SetAllocatorFunctionsEPFPvmS0_EPFvS0_S0_ES0_','getIO':'_ZN5ImGui5GetIOEv','fontPixels':'_ZN11ImFontAtlas18GetTexDataAsRGBA32EPPhPiS2_S2_','newFrame':'_ZN5ImGui8NewFrameEv','render':'_ZN5ImGui6RenderEv','mousePos':'_ZN7ImGuiIO16AddMousePosEventEff','mouseBtn':'_ZN7ImGuiIO19AddMouseButtonEventEib','findWindow':'_ZN5ImGui16FindWindowByNameEPKc','getDrawData':'_ZN5ImGui11GetDrawDataEv','hashData':'_Z10ImHashDataPKvmj','hashStr':'_Z9ImHashStrPKcmj'}
symbols={l.split()[-1]:int(l.split()[0],16) for l in subprocess.check_output(['nm',str(p)],text=True).splitlines() if len(l.split())==3 and l.split()[1]=='T'}
Path('.build/pe_symbols.h').write_text(''.join(f'#define RVA_{k} 0x{symbols[v]-base:x}\n' for k,v in names.items()))
PY
gcc -O2 -Wall -Wno-unused-parameter -Wno-unused-variable -Iinclude -I.build tests/pe_smoke.c -lm -o .build/pe_smoke
.build/pe_smoke mods/trackir/dt_trackir.dll
.build/pe_smoke mods/trackir/dt_trackir.dll restart
.build/pe_smoke mods/trackir/dt_trackir.dll missing
.build/pe_smoke mods/trackir/dt_trackir.dll fallback
.build/pe_smoke mods/trackir/dt_trackir.dll side
.build/pe_smoke mods/trackir/dt_trackir.dll limits
.build/pe_smoke mods/trackir/dt_trackir.dll conflict
.build/pe_smoke mods/trackir/dt_trackir.dll unsupported
