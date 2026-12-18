@echo off
setlocal
cd /d "%~dp0"
if not defined VSCMD_VER (
  for /f "usebackq tokens=*" %%I in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%I\VC\Auxiliary\Build\vcvars64.bat"
  if not defined VSCMD_VER exit /b 1
)
if not exist build mkdir build
if not exist dist mkdir dist
fxc /nologo /O3 /T cs_5_0 /E CS /Fh build\cs.h /Vn headerCode src\headers.hlsl || exit /b 1
fxc /nologo /O3 /T vs_5_0 /E VS /Fh build\vs.h /Vn vertexCode src\map.hlsl || exit /b 1
fxc /nologo /O3 /T ps_5_0 /E PS /Fh build\ps.h /Vn pixelCode src\map.hlsl || exit /b 1
rc /nologo /fo build\app.res src\app.rc || exit /b 1
cl /nologo /std:c++20 /utf-8 /EHsc /O2 /MT /W4 /permissive- /DUNICODE /D_UNICODE /DNOMINMAX /DWINRT_NO_SOURCE_LOCATION /Ibuild /Fobuild\ src\app.cpp build\app.res /Fedist\DarkExcel.exe /link /SUBSYSTEM:WINDOWS windowsapp.lib d3d11.lib dxgi.lib dcomp.lib dwmapi.lib user32.lib shell32.lib gdi32.lib advapi32.lib comctl32.lib ole32.lib
exit /b %errorlevel%
