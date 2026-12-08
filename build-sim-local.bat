@echo off
setlocal
set "CPZ=D:\CardputerZero"
set "PROJ=%CPZ%\projects\ZeroiOSSideload"
set "PATH=%CPZ%\tools\cmake\bin;%CPZ%\tools\ninja;%CPZ%\tools\mingw64\bin;%PATH%"

echo === CONFIGURE
cmake -S "%PROJ%" -B "%PROJ%\build\mingw64" -G "Ninja Multi-Config" ^
  -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ ^
  -DCMAKE_PREFIX_PATH="%CPZ%\tools\deps" ^
  -DUSE_DESKTOP=ON ^
  -DFETCHCONTENT_BASE_DIR="%CPZ%\cache\deps" ^
  -DFETCHCONTENT_FULLY_DISCONNECTED=ON ^
  -DCMAKE_CONFIGURATION_TYPES="Debug;Release"
if errorlevel 1 goto :fail

echo === BUILD
cmake --build "%PROJ%\build\mingw64" --config Debug -j 4
if errorlevel 1 goto :fail

echo === OK
exit /b 0

:fail
echo === FAILED
exit /b 1
