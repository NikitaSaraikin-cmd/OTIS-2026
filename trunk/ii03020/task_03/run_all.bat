@echo off
cd /d "%~dp0"

echo =======================================
echo  [STEP 1/4] Configuring and Building...
echo =======================================
if not exist build mkdir build
cd build
cmake .. -G "MinGW Makefiles"
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configuration failed!
    exit /b %ERRORLEVEL%
)
cmake --build .
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    exit /b %ERRORLEVEL%
)

echo =======================================
echo  [STEP 2/4] Running Google Test Suite...
echo =======================================
ctest --output-on-failure
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Unit tests failed!
    exit /b %ERRORLEVEL%
)
cd ..

echo =======================================
echo  [STEP 3/4] Generating Plots...
echo =======================================
py -3 plot_results.py
if %ERRORLEVEL% NEQ 0 (
    echo [WARNING] Plot generation skipped or failed.
)

echo =======================================
echo  [STEP 4/4] Generating Doxygen Docs...
echo =======================================
doxygen Doxyfile
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Doxygen generation failed!
    exit /b %ERRORLEVEL%
)

echo =======================================
echo  Execution Finished Successfully!
echo =======================================
pause
