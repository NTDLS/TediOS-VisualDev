@ECHO OFF
REM Builds Visual Dev, with the libraries of TediOS that it needs. The results go to FileSystem. TediOS is where TEDIOS_SYSTEM says, or else in the
REM directory TediOS-System next to this one. It makes Setup\Output\VisualDev-Setup.bxe, which installs Visual Dev: it is not on the images.
REM   Build.bat          Compiles only what has changed.
REM   Build.bat debug    The Debug build instead of Release. It goes to Obj\Debug\FileSystem.
REM   Build.bat clean    Compiles everything in here again. Also after debug: Build.bat debug clean
SETLOCAL
IF NOT DEFINED TEDIOS_SYSTEM SET TEDIOS_SYSTEM=%~dp0..\TediOS-System
IF NOT EXIST "%TEDIOS_SYSTEM%\Source\Common\BuildRepositories.bat" (
	ECHO TediOS is not in %TEDIOS_SYSTEM%. Set TEDIOS_SYSTEM to its directory.
	EXIT /B 1
)
CALL "%TEDIOS_SYSTEM%\Source\Common\BuildRepositories.bat" %* "%~dp0."
EXIT /B %ERRORLEVEL%
