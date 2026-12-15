@echo off
setlocal enabledelayedexpansion

set "GXX="
if exist "C:\Program Files (x86)\Embarcadero\Dev-Cpp\TDM-GCC-64\bin\g++.exe" set "GXX=C:\Program Files (x86)\Embarcadero\Dev-Cpp\TDM-GCC-64\bin\g++.exe"
if exist "C:\Program Files\Embarcadero\Dev-Cpp\TDM-GCC-64\bin\g++.exe" set "GXX=C:\Program Files\Embarcadero\Dev-Cpp\TDM-GCC-64\bin\g++.exe"
if exist "C:\Dev-Cpp\TDM-GCC-64\bin\g++.exe" set "GXX=C:\Dev-Cpp\TDM-GCC-64\bin\g++.exe"
if exist "C:\Dev-Cpp\MinGW64\bin\g++.exe" set "GXX=C:\Dev-Cpp\MinGW64\bin\g++.exe"

if "%GXX%"=="" (
  where g++ >nul 2>nul
  if not errorlevel 1 set "GXX=g++"
)

if "%GXX%"=="" (
  echo [x] g++ not found.
  echo     Edit build.bat and put your g++.exe path into GXX,
  echo     or add Dev-Cpp\TDM-GCC-64\bin to PATH.
  exit /b 1
)

echo [1/2] compiling ...
"%GXX%" -std=c++11 -Wall -Wextra -O2 src\main.cpp -o libseat.exe
if errorlevel 1 (
  echo [x] compile failed.
  exit /b 1
)

echo [2/2] running ...
libseat.exe
