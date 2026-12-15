@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
if not exist build\checks mkdir build\checks
ml64 /nologo /c /DCHECKS /I src /I tests /Fo build\checks.obj src\app.asm || exit /b 1
link /nologo /SUBSYSTEM:CONSOLE /MACHINE:X64 /ENTRY:Verify /OUT:build\checks.exe build\checks.obj kernel32.lib user32.lib gdi32.lib winmm.lib ole32.lib shell32.lib setupapi.lib advapi32.lib ktmw32.lib || exit /b 1
pushd build\checks || exit /b 1
..\checks.exe
set "result=%errorlevel%"
popd
if not "%result%"=="0" (
    echo Check %result% failed. See tests\checks.inc.
    exit /b 1
)
echo All checks passed.
