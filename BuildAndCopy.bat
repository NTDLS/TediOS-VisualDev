@ECHO OFF
REM Builds Visual Dev, and copies what has changed to a TediOS that is running, over the network. On TediOS, run "fileserv": it displays the address.
REM   BuildAndCopy.bat 192.168.1.50        Or address:port. Without one, the address in TEDIOS_SERVER.
REM   BuildAndCopy.bat 192.168.1.50 -y     Also replaces what comes with Visual Dev and is not the same there, like the templates.
REM Set TEDIOS_PASSWORD if fileserv was started with a password. When the libraries there are not the ones that Visual Dev was built with, it
REM could not start, so nothing is copied. For what else can be added, see "tft help" and its command update.
SETLOCAL
IF NOT "%~1"=="" SET TEDIOS_SERVER=%~1
IF NOT DEFINED TEDIOS_SERVER (
	ECHO Usage: BuildAndCopy.bat ^<address of TediOS^>[:port] [-y]
	ECHO Run "fileserv" on TediOS: it displays the address. Or set TEDIOS_SERVER.
	EXIT /B 1
)
IF NOT DEFINED TEDIOS_SYSTEM SET TEDIOS_SYSTEM=%~dp0..\TediOS-System

CALL "%~dp0Build.bat" || EXIT /B 1
IF NOT EXIST "%TEDIOS_SYSTEM%\Tools\Bin\tft.exe" CALL "%TEDIOS_SYSTEM%\BuildTools.bat" || EXIT /B 1
"%TEDIOS_SYSTEM%\Tools\Bin\tft.exe" update "%~dp0FileSystem" %2 %3 %4
EXIT /B %ERRORLEVEL%
