@echo off
rem Builds out\hourai.dll (32-bit x86).
rem Optional env vars:
rem   VSDEVCMD   path to VsDevCmd.bat (auto-detected via vswhere if unset)
rem   NOMATCH=1  omit inline_decisions.txt and PE timestamp stamping (for custom/dev builds)
setlocal
cd /d "%~dp0"
if not defined VSDEVCMD (
  set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
  if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%P in (`"%VSWHERE%" -all -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
      if not defined VSDEVCMD if exist "%%P\VC\Tools\MSVC\14.39.*" if exist "%%P\Common7\Tools\VsDevCmd.bat" set "VSDEVCMD=%%P\Common7\Tools\VsDevCmd.bat"
    )
    if not defined VSDEVCMD (
      for /f "usebackq delims=" %%P in (`"%VSWHERE%" -all -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
        if exist "%%P\Common7\Tools\VsDevCmd.bat" set "VSDEVCMD=%%P\Common7\Tools\VsDevCmd.bat"
      )
    )
  )
)
if not defined VSDEVCMD (
  for %%D in (
    "C:\BuildTools_17.9.3"
    "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
    "C:\Program Files\Microsoft Visual Studio\2022\BuildTools"
    "C:\Program Files\Microsoft Visual Studio\2022\Community"
    "C:\Program Files\Microsoft Visual Studio\2022\Professional"
    "C:\Program Files\Microsoft Visual Studio\2022\Enterprise"
  ) do (
    if not defined VSDEVCMD if exist "%%~D\Common7\Tools\VsDevCmd.bat" set "VSDEVCMD=%%~D\Common7\Tools\VsDevCmd.bat"
  )
)
if not defined VCToolsInstallDir (
  if not defined VSDEVCMD (
    echo ERROR: Visual Studio 2022 / Build Tools not found. Set VSDEVCMD to your VsDevCmd.bat path or run from an x86 Developer Command Prompt.
    exit /b 1
  )
  call "%VSDEVCMD%" -arch=x86 -host_arch=x64 -vcvars_ver=14.39 -winsdk=10.0.22621.0 -no_logo >nul 2>&1
  if errorlevel 1 (
    echo Note: exact 14.39 / 10.0.22621.0 vcvars not found, falling back to default x86 toolchain ^(SHA256 will differ^).
    call "%VSDEVCMD%" -arch=x86 -host_arch=x64 -no_logo >nul 2>&1
  )
)

set CF=/O2 /Oy- /GS- /MD /GL /EHsc /GR- /DNDEBUG /D_WINDLL /DUNICODE /D_UNICODE
set AF=/std:c++20
set SRC=src
set TP=third_party

if not exist out mkdir out
del /q out\*.obj out\hourai.res 2>nul

cl /nologo %CF% %AF% /I%SRC% /I%TP%\kiero /I%TP% /I%TP%\imgui /I%TP%\detours\include /Fo:out\ /c ^
  %SRC%\hourai.cpp %SRC%\scan.cpp %SRC%\pch.cpp > out\cl.log 2>&1
if errorlevel 1 (echo cl author failed, see out\cl.log & exit /b 1)

cl /nologo %CF% %AF% /I%TP%\kiero /I%TP%\minhook\include /I%TP% /I%TP%\imgui /Fo:out\ /c ^
  %TP%\kiero\kiero.cpp ^
  %TP%\imgui\imgui.cpp %TP%\imgui\imgui_draw.cpp %TP%\imgui\imgui_widgets.cpp %TP%\imgui\imgui_tables.cpp ^
  %TP%\imgui\backends\imgui_impl_win32.cpp %TP%\imgui\backends\imgui_impl_dx9.cpp >> out\cl.log 2>&1
if errorlevel 1 (echo cl imgui/kiero failed, see out\cl.log & exit /b 1)

cl /nologo %CF% /Fo:out\ /c ^
  %TP%\minhook\src\hook.c %TP%\minhook\src\buffer.c %TP%\minhook\src\trampoline.c %TP%\minhook\src\hde\hde32.c >> out\cl.log 2>&1
if errorlevel 1 (echo cl minhook failed, see out\cl.log & exit /b 1)

rc /nologo /fo out\hourai.res %SRC%\hourai.rc
if errorlevel 1 (echo rc failed & exit /b 1)

set VSLIBS=kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib
for %%I in ("%SRC%") do set SRCABS=%%~fI
set INLDEC=/d2:-InlineDecisions:%SRCABS%\inline_decisions.txt
if defined NOMATCH set INLDEC=

link /nologo /MANIFEST:EMBED /MANIFESTUAC:NO /DLL /LTCG /BASE:0x10000000 /MAP:out\h.map /OUT:out\hourai.dll %INLDEC% ^
  out\hourai.obj out\pch.obj ^
  out\imgui.obj out\imgui_draw.obj out\imgui_impl_dx9.obj out\imgui_impl_win32.obj out\imgui_tables.obj out\imgui_widgets.obj ^
  out\kiero.obj out\buffer.obj out\hde32.obj out\hook.obj out\trampoline.obj out\scan.obj ^
  out\hourai.res %VSLIBS% d3d9.lib %TP%\detours\lib.X86\detours.lib > out\link.log 2>&1
if errorlevel 1 (echo link failed, see out\link.log & exit /b 1)

if not defined NOMATCH (
  python -I tools\set_timestamp.py out\hourai.dll
  if errorlevel 1 (echo timestamp stamping failed & exit /b 1)
)

echo Built out\hourai.dll
