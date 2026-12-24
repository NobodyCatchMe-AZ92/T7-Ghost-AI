@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
cl /nologo /std:c++20 /O2 /EHsc /DWIN32_LEAN_AND_MEAN /DNOMINMAX profile_test.cpp /Fo..\build\ /Fe:..\build\profile_test.exe >nul || exit /b 1
cl /nologo /std:c++20 /O2 /EHsc tourney_test.cpp /Fo..\build\ /Fe:..\build\tourney_test.exe >nul || exit /b 1
cl /nologo /std:c++20 /O2 /EHsc csf_test.cpp /Fo..\build\ /Fe:..\build\csf_test.exe >nul || exit /b 1
cl /nologo /std:c++20 /O2 /EHsc addons_test.cpp /Fo..\build\ /Fe:..\build\addons_test.exe >nul || exit /b 1
cl /nologo /std:c++20 /O2 /EHsc secret_test.cpp /Fo..\build\ /Fe:..\build\secret_test.exe >nul || exit /b 1
cl /nologo /std:c++20 /O2 /EHsc savesafe_test.cpp shell32.lib /Fo..\build\ /Fe:..\build\savesafe_test.exe >nul || exit /b 1
