@ECHO OFF
REM Builds Visual Dev, with the libraries of TightOS that it needs. The results go to FileSystem. TightOS is where TIGHTOS_SYSTEM says, or else in the
REM directory TightOS-System next to this one. It makes Setup\Output\VisualDev-Setup.bxe, which installs Visual Dev: it is not on the images.
REM   Build.bat          Compiles only what has changed.
REM   Build.bat debug    The Debug build instead of Release. It goes to Obj\Debug\FileSystem.
REM   Build.bat clean    Compiles everything in here again. Also after debug: Build.bat debug clean
SETLOCAL
IF NOT DEFINED TIGHTOS_SYSTEM SET TIGHTOS_SYSTEM=%~dp0..\TightOS-System
IF NOT EXIST "%TIGHTOS_SYSTEM%\Source\Common\BuildRepositories.bat" (
	ECHO TightOS is not in %TIGHTOS_SYSTEM%. Set TIGHTOS_SYSTEM to its directory.
	EXIT /B 1
)
CALL "%TIGHTOS_SYSTEM%\Source\Common\BuildRepositories.bat" %* "%~dp0."
EXIT /B %ERRORLEVEL%
