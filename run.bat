@echo off
cd /d "%~dp0"
if not exist build\pc_builder.exe (
    echo Building the C++ engine...
    if not exist build mkdir build
    g++ -std=c++17 -O2 src\main.cpp src\components.cpp src\database.cpp src\compatibility.cpp src\recommender.cpp src\report.cpp -o build\pc_builder.exe || (echo Build failed & pause & exit /b 1)
)
python -c "import customtkinter" 2>nul || python -m pip install customtkinter
python app\ui.py
if errorlevel 1 pause
