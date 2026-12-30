@echo off
cd /d "%~dp0"
if exist quan_gan_day.exe goto run
where g++ >nul 2>nul
if errorlevel 1 goto nogcc
echo Dang bien dich, vui long doi...
g++ -std=gnu++11 -O2 -static main.cpp -o quan_gan_day.exe
if errorlevel 1 goto fail
:run
quan_gan_day.exe
pause
exit /b
:nogcc
echo Khong tim thay g++. Hay cai Dev-C++, Code::Blocks (ban kem MinGW) hoac MSYS2,
echo hoac mo main.cpp bang Visual Studio roi chay.
pause
exit /b 1
:fail
echo Bien dich loi. Hay chup lai man hinh nay.
pause
exit /b 1
