@echo off
rem WHAT REMAINS - build with the Windows toolchain, no dependencies.
setlocal
if not exist build mkdir build

where cl >nul 2>nul
if %errorlevel%==0 goto msvc

where g++ >nul 2>nul
if %errorlevel%==0 goto mingw

echo No C++ compiler found. Install Visual Studio Build Tools or MinGW.
exit /b 1

:msvc
cl /nologo /std:c++17 /O2 /EHsc /DNDEBUG /Isrc ^
   src\platform\win32_main.cpp src\game\game.cpp ^
   /Fe:build\WhatRemains.exe /link /SUBSYSTEM:WINDOWS ^
   gdi32.lib user32.lib ole32.lib winmm.lib uuid.lib
goto done

:mingw
g++ -std=c++17 -O2 -DNDEBUG -Isrc -mwindows ^
    src\platform\win32_main.cpp src\game\game.cpp ^
    -o build\WhatRemains.exe -lgdi32 -luser32 -lole32 -lwinmm -luuid
goto done

:done
if exist build\WhatRemains.exe echo Built build\WhatRemains.exe
endlocal
