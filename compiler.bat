@echo off
rem compiler.bat : fabrique build\PopsBangs.asi (sans argument) ou un essai
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
cd /d "%~dp0build" || exit /b 1
set "OPT=/nologo /utf-8 /std:c++17 /EHsc /W4 /O2 /Gy /MT /DNOMINMAX"
if "%~1"=="" (
  cl %OPT% /LD ..\src\popsbangs.cpp /Fe:PopsBangs.asi /link /NOIMPLIB /OPT:REF /OPT:ICF /Brepro user32.lib ole32.lib || exit /b 1
) else (
  cl %OPT% /DPOPS_ESSAI /DPOPS_CONST= /I..\src ..\essais\%~1.cpp /Fe:%~1.exe /link user32.lib ole32.lib || exit /b 1
)
del /q *.obj *.exp *.lib 2>nul
echo COMPILATION OK
