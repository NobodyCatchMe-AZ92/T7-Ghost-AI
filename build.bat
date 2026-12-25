@echo off
setlocal
set VSDIR=C:\Program Files\Microsoft Visual Studio\2022\Community
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist build mkdir build
set MH=third_party\minhook\src
set IG=third_party\imgui
cl /nologo /O2 /MT /W3 /c /Ithird_party\minhook\include /Fobuild\ %MH%\hook.c %MH%\buffer.c %MH%\trampoline.c %MH%\hde\hde64.c || exit /b 1
rem Dear ImGui (in-game settings panel, overlay.hpp). NDEBUG: its asserts would embed build-machine source paths
cl /nologo /std:c++20 /O2 /MT /EHsc /W3 /c /DNDEBUG /DUNICODE /D_UNICODE /I%IG% /I%IG%\backends /Fobuild\ ^
   %IG%\imgui.cpp %IG%\imgui_draw.cpp %IG%\imgui_tables.cpp %IG%\imgui_widgets.cpp %IG%\backends\imgui_impl_dx11.cpp %IG%\backends\imgui_impl_win32.cpp || exit /b 1
set OBJS=build\hook.obj build\buffer.obj build\trampoline.obj build\hde64.obj build\imgui.obj build\imgui_draw.obj build\imgui_tables.obj build\imgui_widgets.obj build\imgui_impl_dx11.obj build\imgui_impl_win32.obj
set INC=/Ithird_party\minhook\include /I%IG% /I%IG%\backends
set LIBS=user32.lib bcrypt.lib d3d11.lib d3dcompiler.lib gdi32.lib dwmapi.lib ole32.lib shell32.lib windowscodecs.lib
rem Jukebox Infinity built in (v1.4 item 12): the standalone's own code (jukebox\, tools\sync_jukebox.py) + its decoders
set JBFLAGS=/nologo /std:c++20 /O2 /MT /EHsc /W3 /c /DT7JB_EMBEDDED /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /Ithird_party\minhook\include /Ijukebox\third_party\dr_libs
if not exist build\jb mkdir build\jb
cl %JBFLAGS% /Zi /Fdbuild\jb\ /Fobuild\jb\ jukebox\src\main.cpp jukebox\src\decoders.cpp || exit /b 1
if not exist build\public\jb mkdir build\public\jb
cl %JBFLAGS% /DNDEBUG /Fobuild\public\jb\ jukebox\src\main.cpp jukebox\src\decoders.cpp || exit /b 1
cl /nologo /std:c++20 /O2 /MT /EHsc /W3 /bigobj /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX %INC% ^
   src\main.cpp src\proxy_multi.cpp %OBJS% build\jb\main.obj build\jb\decoders.obj ^
   /Fobuild\ /Fdbuild\ /Zi /LD /Fe:build\dinput8.dll ^
   /link /DEF:src\proxy.def /DEBUG /OPT:REF /OPT:ICF %LIBS% || exit /b 1
echo built build\dinput8.dll
rem public build (T7_PUBLIC): AI + learning + settings panel only, no recorders/traces/dev hotkeys, no debug symbols
if not exist build\public mkdir build\public
rem version information for the public DLL only (src\version.rc). Do NOT add /RELEASE to the link line: a filled-in PE
rem checksum made Microsoft's scanner flag every test build as a trojan (2026-12-26); an empty one does not.
rc /nologo /fo build\public\version.res src\version.rc || exit /b 1
cl /nologo /std:c++20 /O2 /MT /EHsc /W3 /bigobj /DNDEBUG /DT7_PUBLIC /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX %INC% ^
   src\main.cpp src\proxy_multi.cpp %OBJS% build\public\jb\main.obj build\public\jb\decoders.obj build\public\version.res ^
   /Fobuild\public\ /LD /Fe:build\public\dinput8.dll ^
   /link /DEF:src\proxy.def /OPT:REF /OPT:ICF %LIBS% || exit /b 1
echo built build\public\dinput8.dll
rem v2.0 W5: the sample plugins (build\addon_plugins\ship = the add-on that ships pre-installed in !ADD-ONs)
call addons\samples\build_samples.bat || exit /b 1
