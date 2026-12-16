@echo off
cd /d %~dp0
if exist build\Release\heist.exe (
    start "" build\Release\heist.exe
) else (
    start "" build\heist.exe
)
