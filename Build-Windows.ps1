# Optional native Microsoft x64 rebuild; requires VS 2022 Build Tools (Desktop development with C++).
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (!(Test-Path $vswhere)) { throw 'Visual Studio Build Tools with Desktop development with C++ is required.' }
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'No x64 MSVC toolset found.' }
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
Push-Location $root
try {
    New-Item -ItemType Directory -Force .build\msvc | Out-Null
    $imgui = 'third_party\imgui-1.92.9-docking'
    $cfg = '/FIinclude\imconfig_game.h /DIMGUI_DISABLE_TIME_FUNCTIONS /DIMGUI_DISABLE_FILE_FUNCTIONS /DIMGUI_DISABLE_DEFAULT_ALLOCATORS'
    $cpp = "cl /nologo /TP /std:c++17 /O2 /W1 /MT /EHsc /DNDEBUG /Iinclude /I$imgui $cfg /c /Fo.build\msvc\ src\menu_ui.cpp $imgui\imgui.cpp $imgui\imgui_draw.cpp $imgui\imgui_widgets.cpp $imgui\imgui_tables.cpp"
    $c = 'cl /nologo /TC /std:c11 /O2 /W3 /MT /Iinclude /c src\trackir.c /Fo.build\msvc\trackir.obj'
    $link = 'cl /nologo /LD /MT .build\msvc\trackir.obj .build\msvc\menu_ui.obj .build\msvc\imgui.obj .build\msvc\imgui_draw.obj .build\msvc\imgui_widgets.obj .build\msvc\imgui_tables.obj /Fe:mods\trackir\dt_trackir.dll /link user32.lib advapi32.lib kernel32.lib'
    $batch = @(
        '@echo off'
        ('call "' + $vcvars + '" || exit /b 1')
        ($c + ' || exit /b 1')
        ($cpp + ' || exit /b 1')
        ($link + ' || exit /b 1')
    )
    Set-Content -Path .build\msvc\build.cmd -Value $batch -Encoding Ascii
    & cmd.exe /d /c .build\msvc\build.cmd
    if ($LASTEXITCODE -ne 0) { throw "MSVC compilation failed: $LASTEXITCODE" }
    Remove-Item mods\trackir\dt_trackir.lib,mods\trackir\dt_trackir.exp -ErrorAction SilentlyContinue
    Write-Host "Built: $root\mods\trackir\dt_trackir.dll"
} finally { Pop-Location }
