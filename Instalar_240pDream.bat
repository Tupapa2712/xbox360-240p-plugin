@echo off
rem 240p Dream installer launcher
title 240p Dream - Instalador
if exist "%~dp0installer\publish\240pDream_Installer.exe" (
    start "" "%~dp0installer\publish\240pDream_Installer.exe"
) else if exist "%~dp0240pDream_Installer.exe" (
    start "" "%~dp0240pDream_Installer.exe"
) else (
    echo No se encontro 240pDream_Installer.exe.
    pause
)
