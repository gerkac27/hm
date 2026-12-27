@echo off
setlocal
:: Build version.dll co-op proxy for Hello Neighbor 1.4 (30828).
:: Run from an "x64 Native Tools Command Prompt for VS" (or let it auto-find vcvars).

set VCVARS=
if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" ^
    set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if exist "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat" ^
    set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat"

if defined VCVARS call "%VCVARS%"
if not defined VCINSTALLDIR (
    echo MSVC not found. Open "x64 Native Tools Command Prompt" and re-run build.bat
    exit /b 1
)

if not exist build mkdir build

cl /LD /EHsc /O2 /std:c++17 ^
   /I src /I src\ue /I src\net /I src\coop ^
   src\version_proxy.cpp src\version_stubs.cpp ^
   src\ue\reflection.cpp src\ue\hooks.cpp ^
   src\net\udp_socket.cpp ^
   src\coop\session.cpp src\coop\actors.cpp src\coop\world_sync.cpp src\coop\module_dir.cpp ^
   /link ws2_32.lib kernel32.lib /OUT:build\version.dll

if exist build\version.dll (echo. & echo OK: build\version.dll) else (echo. & echo BUILD FAILED)
