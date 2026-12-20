@echo off
rem Rebuilds third_party\detours\lib.X86\detours.lib (Detours 24357c6, x86) using its stock nmake Makefile.
rem Usage: build_detours.bat [path-to-a-Windows-SDK-Include-root]
rem   With no argument the default Windows SDK headers are used; pass an Include root such as
rem   "C:\Program Files (x86)\Windows Kits\10\Include\10.0.19041.0" to build against another SDK.
setlocal
cd /d "%~dp0"
if not defined VSDEVCMD (
  set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
  if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%P in (`"%VSWHERE%" -latest -products * -property installationPath`) do (
      if exist "%%P\VC\Tools\MSVC" if exist "%%P\Common7\Tools\VsDevCmd.bat" set "VSDEVCMD=%%P\Common7\Tools\VsDevCmd.bat"
    )
  )
)
if not defined VSDEVCMD (
  for %%D in (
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
  call "%VSDEVCMD%" -arch=x86 -host_arch=x64 -no_logo >nul 2>&1
  if errorlevel 1 (
    echo ERROR: "%VSDEVCMD%" failed to set up the x86 toolchain.
    exit /b 1
  )
)
if not "%~1"=="" (
  set "INCLUDE=%VCToolsInstallDir%include;%~1\ucrt;%~1\um;%~1\shared"
)
set DETOURS_TARGET_PROCESSOR=X86
pushd third_party\detours\src
nmake /nologo clean >nul 2>&1
nmake /nologo
set RC=%ERRORLEVEL%
popd
exit /b %RC%
