@echo off
setlocal
echo Compilando CS2ESP (x64)...
set "GXX="
where g++.exe >nul 2>nul && set "GXX=g++.exe"
if not defined GXX if exist "C:\msys64\ucrt64\bin\g++.exe" set "GXX=C:\msys64\ucrt64\bin\g++.exe"
if not defined GXX if exist "C:\msys64\mingw64\bin\g++.exe" set "GXX=C:\msys64\mingw64\bin\g++.exe"
if exist "C:\msys64\ucrt64\bin" set "PATH=C:\msys64\ucrt64\bin;%PATH%"

if defined GXX (
    "%GXX%" -std=c++17 -O2 -DUNICODE -D_UNICODE -mwindows -static -static-libgcc -static-libstdc++ main.cpp -o CS2ESP.exe -luser32 -lgdi32 -ldwmapi -lpsapi -lwinmm
) else (
    cl.exe /EHsc /std:c++17 /O2 /D UNICODE /D _UNICODE /Fe:CS2ESP.exe main.cpp /link user32.lib gdi32.lib dwmapi.lib psapi.lib winmm.lib /MACHINE:X64
)

if %errorlevel% == 0 (
    echo Compilacao concluida. Executavel: CS2ESP.exe
) else (
    echo Erro na compilacao.
)
pause
