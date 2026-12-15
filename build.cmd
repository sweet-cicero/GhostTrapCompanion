@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
where ml64 >nul 2>&1
if errorlevel 1 (
    echo Open the x64 Native Tools Command Prompt for Visual Studio.
    exit /b 1
)
ml64 /nologo /c /I src /Fo build\app.obj src\app.asm || exit /b 1
rc /nologo /fo build\app.res assets\app.rc || exit /b 1
link /nologo /SUBSYSTEM:WINDOWS,6.01 /MACHINE:X64 /ENTRY:Start /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA /OUT:build\GhostTrap.exe build\app.obj build\app.res kernel32.lib user32.lib gdi32.lib winmm.lib ole32.lib shell32.lib setupapi.lib advapi32.lib ktmw32.lib || exit /b 1
