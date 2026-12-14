@echo off
title Local AI Coder
cd /d "%~dp0"
python app.py --open %*
if errorlevel 1 pause
