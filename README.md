# TediOS: VisualDev

Visual Dev, the development environment of TediOS: the editor, the project builder and the debugger.

This needs the repository `TediOS-System` next to it, or wherever the environment variable `TEDIOS_SYSTEM` says.

- `Build.bat` builds what is in here and what `Setup\Needs.txt` names, and makes `Setup\Output\VisualDev-Setup.bxe`.
- `BuildAndCopy.bat <address>` builds it and copies what has changed to a running TediOS, where `fileserv` runs.

The documentation is in `FileSystem\Documentation`, and in that of `TediOS-System`: see `Guide\Building.md` there.
