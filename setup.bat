@echo off
cd /d "%~dp0"
python -m venv venv
if errorlevel 1 goto end
venv\Scripts\python.exe -m pip install -r requirements.txt
if not exist .env copy .env.example .env
:end
pause
