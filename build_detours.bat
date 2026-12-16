@echo off
rem Rebuilds third_party\detours\lib.X86\detours.lib (Detours 24357c6, x86) using its stock nmake
rem Makefile against Windows SDK 10.0.19041 headers (required for exact .rdata ordering of
rem _DETOUR_EXE_RESTORE_GUID vs "!").
rem Usage: build_detours.bat <path-to-Windows-SDK-10.0.19041-Include-root>
setlocal
cd /d "%~dp0"
if "%~1"=="" (
  echo Usage: build_detours.bat ^<path-to-Windows-SDK-10.0.19041-Include-root^>
  echo   e.g. build_detours.bat "C:\Program Files (x86)\Windows Kits\10\Include\10.0.19041.0"
  exit /b 1
)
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
set "SDKINC=%~1"
set "INCLUDE=%VCToolsInstallDir%include;%SDKINC%\ucrt;%SDKINC%\um;%SDKINC%\shared"
set DETOURS_TARGET_PROCESSOR=X86
pushd third_party\detours\src
nmake /nologo clean >nul 2>&1
nmake /nologo
set RC=%ERRORLEVEL%
popd
exit /b %RC%
