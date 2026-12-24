@echo off
rem Builds the sample plugins into build\addon_plugins\ :
rem   ship\Fight Info (Sample Plugin)\   the add-on that SHIPS pre-installed in Win64\t7ghost\!ADD-ONs (the author,
rem                                      2026-12-05): fight_info.dll, pack.txt, README.txt, source\ (the .c + the header)
rem   ship\Hitspheres (Sample Plugin)\    v2.0 (2026-12-24): the second pre-installed add-on (plugin interface 2): hitspheres.dll,
rem                                      pack.txt, README.txt, source\ (the .c + the header)
rem   ship\!!EXAMPLE_ADD-ONS\            the example add-ons that SHIP in Win64\t7ghost\!ADD-ONs (the author, 2026-12-05;
rem                                      the mod never reads this folder): addons\examples + the two example plugins
rem                                      built here (Plugin - Hello, Plugin - Every F1 Widget) with their source\
rem   dev\Sample Plugin\, dev\Crash Test 1 (fault)\, dev\Crash Test 2 (game closes)\, dev\Crash Test 3 (crashes later)\
rem                                      test add-ons, never shipped
setlocal
set VSDIR=C:\Program Files\Microsoft Visual Studio\2022\Community
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
set ROOT=..\..\build\addon_plugins
set FI=%ROOT%\ship\Fight Info (Sample Plugin)
set HS=%ROOT%\ship\Hitspheres (Sample Plugin)
set SP=%ROOT%\dev\Sample Plugin
set C1=%ROOT%\dev\Crash Test 1 (fault)
set C2=%ROOT%\dev\Crash Test 2 (game closes)
set C3=%ROOT%\dev\Crash Test 3 (crashes later)
set OBJ=%ROOT%\obj
for %%d in ("%OBJ%" "%FI%\source" "%HS%\source" "%SP%" "%C1%" "%C2%" "%C3%") do if not exist "%%~d" mkdir "%%~d"
cl /nologo /O2 /MT /W3 /LD fight_info\fight_info.c /I.. /Fo"%OBJ%\\" /Fe:"%FI%\fight_info.dll" || exit /b 1
cl /nologo /O2 /MT /W3 /LD hitspheres\hitspheres.c /I.. /Fo"%OBJ%\\" /Fe:"%HS%\hitspheres.dll" || exit /b 1
cl /nologo /O2 /MT /W3 /LD sample_plugin\sample_plugin.c /I.. /Fo"%OBJ%\\" /Fe:"%SP%\sample_plugin.dll" || exit /b 1
cl /nologo /O2 /MT /W3 /LD crash_test\crash_test.c /I.. /Fo"%OBJ%\fault_" /Fe:"%C1%\crash_fault.dll" || exit /b 1
cl /nologo /O2 /MT /W3 /LD /DCRASH_EXIT crash_test\crash_test.c /I.. /Fo"%OBJ%\exit_" /Fe:"%C2%\crash_exit.dll" || exit /b 1
cl /nologo /O2 /MT /W3 /LD /DCRASH_LATER crash_test\crash_test.c /I.. /Fo"%OBJ%\later_" /Fe:"%C3%\crash_later.dll" || exit /b 1
for %%d in ("%FI%" "%HS%" "%SP%" "%C1%" "%C2%" "%C3%") do del /q "%%~d\*.lib" "%%~d\*.exp" 2>nul
copy /y fight_info\pack.txt "%FI%\pack.txt" >nul || exit /b 1
copy /y fight_info\README.txt "%FI%\README.txt" >nul || exit /b 1
copy /y fight_info\fight_info.c "%FI%\source\fight_info.c" >nul || exit /b 1
copy /y ..\t7ghost_addon.h "%FI%\source\t7ghost_addon.h" >nul || exit /b 1
copy /y hitspheres\pack.txt "%HS%\pack.txt" >nul || exit /b 1
copy /y hitspheres\README.txt "%HS%\README.txt" >nul || exit /b 1
copy /y hitspheres\hitspheres.c "%HS%\source\hitspheres.c" >nul || exit /b 1
copy /y ..\t7ghost_addon.h "%HS%\source\t7ghost_addon.h" >nul || exit /b 1
copy /y sample_plugin\pack.txt "%SP%\pack.txt" >nul || exit /b 1
copy /y crash_test\pack_fault.txt "%C1%\pack.txt" >nul || exit /b 1
copy /y crash_test\pack_exit.txt "%C2%\pack.txt" >nul || exit /b 1
copy /y crash_test\pack_later.txt "%C3%\pack.txt" >nul || exit /b 1
rem the example add-ons: a fresh copy of addons\examples every build, then the example plugins into it
set EX=%ROOT%\ship\!!EXAMPLE_ADD-ONS
set EXH=%EX%\Plugin - Hello
set EXW=%EX%\Plugin - Every F1 Widget
if exist "%EX%" rmdir /s /q "%EX%"
xcopy /e /i /q /y ..\examples "%EX%" >nul || exit /b 1
if not exist "%EXW%\source" mkdir "%EXW%\source"
cl /nologo /O2 /MT /W3 /LD "%EXH%\source\hello.c" /I.. /Fo"%OBJ%\hello_" /Fe:"%EXH%\hello.dll" || exit /b 1
cl /nologo /O2 /MT /W3 /LD sample_plugin\sample_plugin.c /I.. /Fo"%OBJ%\widget_" /Fe:"%EXW%\sample_plugin.dll" || exit /b 1
del /q "%EXH%\*.lib" "%EXH%\*.exp" "%EXW%\*.lib" "%EXW%\*.exp" 2>nul
copy /y ..\t7ghost_addon.h "%EXH%\source\t7ghost_addon.h" >nul || exit /b 1
copy /y sample_plugin\sample_plugin.c "%EXW%\source\sample_plugin.c" >nul || exit /b 1
copy /y ..\t7ghost_addon.h "%EXW%\source\t7ghost_addon.h" >nul || exit /b 1
echo built the sample plugins
