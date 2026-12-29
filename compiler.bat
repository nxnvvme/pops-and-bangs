@echo off
rem Builds build\PopsBangs.asi from src. Needs Visual Studio 2022 with the C++ tools.
rem Fabrique build\PopsBangs.asi depuis src. Il faut Visual Studio 2022 avec les outils C++.
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath`) do set "VS=%%i"
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
if not exist "%~dp0build" mkdir "%~dp0build"
cd /d "%~dp0build" || exit /b 1
cl /nologo /utf-8 /std:c++17 /EHsc /W4 /O2 /Gy /MT /DNOMINMAX /LD ..\src\popsbangs.cpp /Fe:PopsBangs.asi /link /NOIMPLIB /OPT:REF /OPT:ICF /Brepro user32.lib ole32.lib || exit /b 1
del /q *.obj *.exp *.lib 2>nul
echo COMPILATION OK
