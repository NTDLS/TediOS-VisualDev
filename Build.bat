@ECHO OFF
REM Builds Visual Dev, with the libraries of TediOS that it needs. The results go to FileSystem. TediOS is where TEDIOS_SYSTEM says, or else in the
REM directory TediOS-System next to this one: BuildEverything.bat there makes the images.
REM   Build.bat          Compiles only what has changed.
REM   Build.bat clean    Compiles everything in here again.
SETLOCAL
IF NOT DEFINED TEDIOS_SYSTEM SET TEDIOS_SYSTEM=%~dp0..\TediOS-System
IF NOT EXIST "%TEDIOS_SYSTEM%\Source\Common\BuildRepositories.bat" (
	ECHO TediOS is not in %TEDIOS_SYSTEM%. Set TEDIOS_SYSTEM to its directory.
	EXIT /B 1
)
SET CLEAN=
IF /I "%~1"=="clean" SET CLEAN=clean
CALL "%TEDIOS_SYSTEM%\Source\Common\BuildRepositories.bat" %CLEAN% "%~dp0."
EXIT /B %ERRORLEVEL%
