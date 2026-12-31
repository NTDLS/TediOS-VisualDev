# TightOS: VisualDev

Visual Dev is the defacto integrated development environment for [TightOS](https://github.com/NTDLS/TightOS-System), which includes the editor,  project builder and the debugger.

## Building

This needs the repository `TightOS-System` next to it, or wherever the environment variable `TIGHTOS_SYSTEM` says.

- `Build.bat` builds what is in here and what `Setup\Needs.txt` names, and makes `Setup\Output\VisualDev-Setup.bxe`.
- `BuildAndCopy.bat <address>` builds it and copies what has changed to a running TightOS, where `fileserv` runs.

The documentation is in `FileSystem\Documentation`, and in that of `TightOS-System`: see `Guide\Building.md` there.
