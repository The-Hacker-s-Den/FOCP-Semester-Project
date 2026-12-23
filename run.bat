@echo off
setlocal EnableExtensions

set "REPO_URL=https://github.com/The-Hacker-s-Den/FOCP-Semester-Project.git"
set "REPO_DIR=FOCP-Semester-Project"
set "EXE_NAME=pawchain.exe"
set "PUSHED_ROOT=0"
set "PUSHED_REPO=0"
set "EXIT_CODE=0"
set "STATIC_RETRIED=0"

pushd "%~dp0" >nul 2>&1
if errorlevel 1 (
    echo [ERROR] Could not access script directory.
    goto :fail
)
set "PUSHED_ROOT=1"

rem ==========================================================================
rem 1. Ensure Git is installed and executable
rem ==========================================================================
call :ensure_git
if errorlevel 1 goto :fail

rem ==========================================================================
rem 2. Ensure g++ is installed and executable
rem ==========================================================================
call :ensure_gpp
if errorlevel 1 goto :fail

rem ==========================================================================
rem 3. Clone or update the repository (with automatic recovery on errors)
rem ==========================================================================
call :sync_repo
if errorlevel 1 goto :fail

pushd "%REPO_DIR%" >nul 2>&1
if errorlevel 1 (
    echo [ERROR] Could not enter directory "%REPO_DIR%".
    goto :fail
)
set "PUSHED_REPO=1"

rem ==========================================================================
rem 4. Verify required source files exist (restore from Git if missing)
rem ==========================================================================
call :ensure_sources
if errorlevel 1 goto :fail

rem ==========================================================================
rem 5. Compile main.cpp (with automatic recovery and flag fallbacks)
rem ==========================================================================
call :compile_program ""
if errorlevel 1 (
    echo [FIX] Compilation failed. Attempting automatic recovery...
    call :unlock_exe
    call :restore_tracked_files
    call :ensure_sources
    if errorlevel 1 goto :fail
    call :compile_program ""
    if errorlevel 1 (
        echo [FIX] Retrying compilation with -std=c++17...
        call :compile_program "-std=c++17"
    )
    if errorlevel 1 (
        echo [FIX] Retrying compilation with -std=c++11...
        call :compile_program "-std=c++11"
    )
    if errorlevel 1 (
        echo [ERROR] Compilation still failed after automatic fixes.
        echo Review the compiler messages above.
        goto :fail
    )
)

rem ==========================================================================
rem 6. Execute the program (with DLL & crash recovery)
rem ==========================================================================
:run_exe
if not exist "%EXE_NAME%" (
    echo [FIX] "%EXE_NAME%" is missing. Recompiling...
    call :compile_program ""
    if errorlevel 1 (
        call :compile_program "-std=c++17"
    )
    if errorlevel 1 (
        echo [ERROR] Could not rebuild "%EXE_NAME%".
        goto :fail
    )
)

echo Running %EXE_NAME%...
echo.
".\%EXE_NAME%"
set "EXIT_CODE=%ERRORLEVEL%"

rem 0xC0000135 (-1073741515 / 3221225781) = STATUS_DLL_NOT_FOUND
rem 0xC0000139 (-1073741511 / 3221225785) = STATUS_ENTRYPOINT_NOT_FOUND (conflicting DLL on PATH)
if "%EXIT_CODE%"=="-1073741515" goto :fix_dll_issue
if "%EXIT_CODE%"=="3221225781" goto :fix_dll_issue
if "%EXIT_CODE%"=="-1073741511" goto :fix_dll_issue
if "%EXIT_CODE%"=="3221225785" goto :fix_dll_issue

rem 0xC000013A (-1073741510 / 3221225786) = user pressed Ctrl+C
if "%EXIT_CODE%"=="-1073741510" goto :done
if "%EXIT_CODE%"=="3221225786" goto :done

if not "%EXIT_CODE%"=="0" (
    echo.
    echo [WARNING] Program exited unexpectedly with code %EXIT_CODE%.
    call :ask_yes_no "Rebuild cleanly from repository files and run again"
    if errorlevel 1 goto :done
    call :unlock_exe
    call :restore_tracked_files
    call :ensure_sources
    if errorlevel 1 goto :fail
    call :compile_program ""
    if errorlevel 1 (
        call :compile_program "-std=c++17"
    )
    if errorlevel 1 (
        call :compile_program "-std=c++11"
    )
    if errorlevel 1 (
        echo [ERROR] Clean rebuild failed.
        goto :fail
    )
    goto :run_exe
)

goto :done

:fix_dll_issue
if "%STATIC_RETRIED%"=="1" (
    echo.
    echo [ERROR] Program still could not start due to a runtime DLL error (code %EXIT_CODE%).
    goto :fail
)
set "STATIC_RETRIED=1"
echo.
echo [FIX] Runtime DLL error detected (code %EXIT_CODE%).
echo [FIX] Rebuilding with static linking so external DLLs are not required...
call :unlock_exe
call :compile_program "-static -static-libgcc -static-libstdc++"
if errorlevel 1 (
    call :compile_program "-std=c++17 -static -static-libgcc -static-libstdc++"
)
if errorlevel 1 (
    call :compile_program "-std=c++11 -static -static-libgcc -static-libstdc++"
)
if errorlevel 1 (
    echo [ERROR] Static rebuild failed. Ensure MinGW static libraries are installed or add g++'s bin folder to PATH.
    goto :fail
)
goto :run_exe

rem ==========================================================================
rem Subroutines
rem ==========================================================================

:ask_yes_no
choice /C YN /M "%~1"
if "%ERRORLEVEL%"=="1" exit /b 0
exit /b 1

:prepend_path
rem Safely prepends %~1 to PATH outside of any parenthesized block
set "NEW_DIR=%~1"
if "%NEW_DIR%"=="" exit /b 0
set "PATH=%NEW_DIR%;%PATH%"
exit /b 0

:ensure_git
git --version >nul 2>&1
if not errorlevel 1 exit /b 0

echo [FIX] Git not found or not working on PATH. Searching common install locations...
call :find_git_in_common_paths
git --version >nul 2>&1
if not errorlevel 1 exit /b 0

echo [ERROR] Git is not installed.
where winget >nul 2>&1
if errorlevel 1 (
    echo Install Git from https://git-scm.com/ and run this script again.
    exit /b 1
)
call :ask_yes_no "Install Git automatically using winget"
if errorlevel 1 exit /b 1
echo [FIX] Installing Git via winget...
winget install --id Git.Git -e --accept-source-agreements --accept-package-agreements
call :find_git_in_common_paths
git --version >nul 2>&1
if errorlevel 1 (
    echo [ERROR] Git still not found. Restart your terminal or install Git manually.
    exit /b 1
)
exit /b 0

:find_git_in_common_paths
for %%D in (
    "C:\Program Files\Git\cmd"
    "C:\Program Files\Git\bin"
    "C:\Program Files (x86)\Git\cmd"
    "C:\Program Files (x86)\Git\bin"
    "%LOCALAPPDATA%\Programs\Git\cmd"
    "C:\Git\cmd"
) do (
    if exist "%%~D\git.exe" (
        echo [FIX] Found Git at "%%~D". Adding to PATH for this session.
        call :prepend_path "%%~D"
        exit /b 0
    )
)
exit /b 0

:ensure_gpp
g++ --version >nul 2>&1
if not errorlevel 1 exit /b 0

echo [FIX] g++ not found or not working on PATH. Searching common install locations...
call :find_gpp_in_common_paths
g++ --version >nul 2>&1
if not errorlevel 1 exit /b 0

if exist "C:\msys64\usr\bin\pacman.exe" (
    echo [FIX] MSYS2 detected without g++.
    call :ask_yes_no "Install mingw-w64-ucrt-x86_64-gcc via MSYS2 pacman"
    if not errorlevel 1 (
        "C:\msys64\usr\bin\pacman.exe" -Sy --noconfirm mingw-w64-ucrt-x86_64-gcc
        call :find_gpp_in_common_paths
        g++ --version >nul 2>&1
        if not errorlevel 1 exit /b 0
    )
)

echo [ERROR] g++ compiler is not installed.
where winget >nul 2>&1
if errorlevel 1 (
    echo Install MinGW-w64 / MSYS2 g++ and add its bin folder to PATH.
    exit /b 1
)
call :ask_yes_no "Install MinGW-w64 (WinLibs g++) automatically using winget"
if errorlevel 1 exit /b 1
echo [FIX] Installing WinLibs MinGW-w64 via winget...
winget install --id BrechtSanders.WinLibs.POSIX.UCRT -e --accept-source-agreements --accept-package-agreements
call :find_gpp_in_common_paths
g++ --version >nul 2>&1
if errorlevel 1 (
    echo [ERROR] g++ still not found. Restart your terminal or add g++'s bin folder to PATH.
    exit /b 1
)
exit /b 0

:find_gpp_in_common_paths
for %%D in (
    "C:\msys64\ucrt64\bin"
    "C:\msys64\mingw64\bin"
    "C:\msys64\clang64\bin"
    "C:\msys64\mingw32\bin"
    "C:\mingw64\bin"
    "C:\MinGW\bin"
    "C:\TDM-GCC-64\bin"
    "C:\Program Files\CodeBlocks\MinGW\bin"
    "C:\Program Files (x86)\CodeBlocks\MinGW\bin"
    "C:\Dev-Cpp\MinGW64\bin"
    "C:\Program Files (x86)\Dev-Cpp\MinGW64\bin"
    "%LOCALAPPDATA%\Microsoft\WinGet\Links"
) do (
    if exist "%%~D\g++.exe" (
        echo [FIX] Found g++ at "%%~D". Adding to PATH for this session.
        call :prepend_path "%%~D"
        exit /b 0
    )
)
if exist "%LOCALAPPDATA%\Microsoft\WinGet\Packages" (
    for /d %%P in ("%LOCALAPPDATA%\Microsoft\WinGet\Packages\BrechtSanders.WinLibs*") do (
        if exist "%%~P\mingw64\bin\g++.exe" (
            echo [FIX] Found g++ at "%%~P\mingw64\bin". Adding to PATH for this session.
            call :prepend_path "%%~P\mingw64\bin"
            exit /b 0
        )
        if exist "%%~P\mingw32\bin\g++.exe" (
            echo [FIX] Found g++ at "%%~P\mingw32\bin". Adding to PATH for this session.
            call :prepend_path "%%~P\mingw32\bin"
            exit /b 0
        )
    )
)
exit /b 0

:sync_repo
if exist "%REPO_DIR%\.git" (
    echo Repository folder "%REPO_DIR%" already exists. Pulling latest changes...
    git -c core.longpaths=true -C "%REPO_DIR%" pull
    if not errorlevel 1 exit /b 0

    echo [FIX] git pull failed. Attempting automatic repair...
    call :clear_stale_git_lock
    git -C "%REPO_DIR%" merge --abort >nul 2>&1
    git -C "%REPO_DIR%" rebase --abort >nul 2>&1
    git -c core.longpaths=true -C "%REPO_DIR%" pull
    if not errorlevel 1 exit /b 0

    echo [FIX] Checking for local changes blocking the pull...
    set "HAS_LOCAL_CHANGES="
    for /f "delims=" %%S in ('git -C "%REPO_DIR%" status --porcelain 2^>nul') do (
        set "HAS_LOCAL_CHANGES=1"
    )
    if defined HAS_LOCAL_CHANGES (
        echo [FIX] Tracked local changes found. Saving them to Git stash and retrying pull...
        git -C "%REPO_DIR%" stash push -m "run.bat auto-stash" >nul 2>&1
        git -c core.longpaths=true -C "%REPO_DIR%" pull
        if not errorlevel 1 exit /b 0
    )

    echo [WARNING] Could not pull latest changes. Checking if existing local files are usable...
    if exist "%REPO_DIR%\main.cpp" (
        echo [WARNING] Continuing with existing local copy.
        exit /b 0
    )
    echo [FIX] Local repository appears incomplete. Backing up and re-cloning...
    call :backup_and_reclone
    if errorlevel 1 exit /b 1
    exit /b 0
)

if exist "%REPO_DIR%" (
    echo [FIX] Folder "%REPO_DIR%" exists but is not a Git repository.
    call :backup_and_reclone
    if errorlevel 1 exit /b 1
    exit /b 0
)

call :clone_repo
if errorlevel 1 exit /b 1
exit /b 0

:clear_stale_git_lock
if not exist "%REPO_DIR%\.git\index.lock" exit /b 0
tasklist /FI "IMAGENAME eq git.exe" 2>nul | find /I "git.exe" >nul
if errorlevel 1 (
    echo [FIX] Removing stale .git\index.lock file...
    del /f /q "%REPO_DIR%\.git\index.lock" >nul 2>&1
)
exit /b 0

:remove_dir_force
set "TARGET_DIR=%~1"
if "%TARGET_DIR%"=="" exit /b 0
if not exist "%TARGET_DIR%" exit /b 0
attrib -r -s -h "%TARGET_DIR%\*.*" /s /d >nul 2>&1
rmdir /s /q "%TARGET_DIR%" >nul 2>&1
exit /b 0

:backup_and_reclone
set "BACKUP_DIR=%REPO_DIR%_backup_%RANDOM%%RANDOM%"
echo [FIX] Moving "%REPO_DIR%" to "%BACKUP_DIR%"...
move "%REPO_DIR%" "%BACKUP_DIR%" >nul 2>&1
if errorlevel 1 (
    echo [ERROR] Could not move "%REPO_DIR%". Close any programs using files inside it and try again.
    exit /b 1
)
call :clone_repo
if errorlevel 1 exit /b 1
exit /b 0

:clone_repo
echo Cloning repository from %REPO_URL%...
git clone "%REPO_URL%" "%REPO_DIR%"
if not errorlevel 1 exit /b 0

echo [FIX] Initial clone failed. Cleaning up any partial folder and retrying with long paths enabled...
call :remove_dir_force "%REPO_DIR%"
timeout /t 2 /nobreak >nul 2>&1
git -c core.longpaths=true clone "%REPO_URL%" "%REPO_DIR%"
if not errorlevel 1 exit /b 0

echo [FIX] Clone failed again. Cleaning up partial folder...
call :remove_dir_force "%REPO_DIR%"
echo [ERROR] Could not clone repository. Check your internet connection, firewall, or Git certificate setup.
exit /b 1

:check_required_sources
set "MISSING_SOURCE=0"
if not exist "main.cpp" set "MISSING_SOURCE=1"
if not exist "Header Files\crypto_ledger.h" set "MISSING_SOURCE=1"
if not exist "Header Files\mempool_mining.h" set "MISSING_SOURCE=1"
if not exist "Header Files\persistence_stats.h" set "MISSING_SOURCE=1"
exit /b %MISSING_SOURCE%

:ensure_sources
call :check_required_sources
if not errorlevel 1 exit /b 0

echo [FIX] One or more required source files are missing. Restoring from Git...
call :restore_tracked_files
call :check_required_sources
if not errorlevel 1 (
    echo [FIX] Source files restored successfully.
    exit /b 0
)

echo [FIX] Source files could not be restored locally. Re-cloning repository...
popd >nul 2>&1
set "PUSHED_REPO=0"
call :backup_and_reclone
if errorlevel 1 exit /b 1
pushd "%REPO_DIR%" >nul 2>&1
if errorlevel 1 exit /b 1
set "PUSHED_REPO=1"
call :check_required_sources
if errorlevel 1 (
    echo [ERROR] Required source files are still missing after re-cloning.
    exit /b 1
)
exit /b 0

:restore_tracked_files
git checkout -- . >nul 2>&1
if errorlevel 1 (
    git reset --hard HEAD >nul 2>&1
)
exit /b 0

:unlock_exe
if not exist "%EXE_NAME%" exit /b 0
del /f /q "%EXE_NAME%" >nul 2>&1
if not exist "%EXE_NAME%" exit /b 0
echo [FIX] "%EXE_NAME%" appears to be locked. Closing running instance...
taskkill /F /IM "%EXE_NAME%" >nul 2>&1
timeout /t 1 /nobreak >nul 2>&1
del /f /q "%EXE_NAME%" >nul 2>&1
if exist "%EXE_NAME%" (
    echo [WARNING] Could not delete "%EXE_NAME%". Close any program or antivirus scanning it and retry.
    exit /b 1
)
exit /b 0

:compile_program
set "EXTRA_FLAGS=%~1"
call :unlock_exe
if errorlevel 1 exit /b 1
if "%EXTRA_FLAGS%"=="" (
    echo Compiling main.cpp into %EXE_NAME%...
    g++ main.cpp -o "%EXE_NAME%"
) else (
    echo Compiling main.cpp into %EXE_NAME% (%EXTRA_FLAGS%^)...
    g++ %EXTRA_FLAGS% main.cpp -o "%EXE_NAME%"
)
if errorlevel 1 exit /b 1
if not exist "%EXE_NAME%" (
    echo [ERROR] Compiler reported success, but "%EXE_NAME%" was not created.
    exit /b 1
)
exit /b 0

:fail
set "EXIT_CODE=1"
echo.
echo Script stopped due to an error.
goto :cleanup

:done
echo.
echo Program exited with code %EXIT_CODE%.

:cleanup
if "%PUSHED_REPO%"=="1" popd >nul 2>&1
if "%PUSHED_ROOT%"=="1" popd >nul 2>&1
pause
exit /b %EXIT_CODE%
