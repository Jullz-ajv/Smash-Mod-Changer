@echo off
chcp 65001 >nul
title Ultimate Mod Changer (PC)
cd /d "%~dp0"
where python >nul 2>&1
if errorlevel 1 (
  echo.
  echo  [X] No encuentro Python. Instalalo desde https://www.python.org/downloads/
  echo      (marca "Add Python to PATH" en el instalador) o usa el .exe en su lugar.
  echo.
  pause & exit /b 1
)
python mod_changer_portable.py
if errorlevel 1 pause
