# TediOS: VisualDev

Visual Dev, the development environment of TediOS: the editor, the project builder and the debugger.

This needs the repository `TediOS-System` next to it, or wherever the environment variable `TEDIOS_SYSTEM` says.

- `Build.bat` builds what is in here. The results go to `FileSystem`.
- `BuildAndCopy.bat <address>` builds it and copies what has changed to a running TediOS, where `fileserv` runs.
- `BuildEverything.bat` in `TediOS-System` builds all repositories, and makes the images.

The documentation is in `FileSystem\Documentation`, and in that of `TediOS-System`: see `Guide\Building.md` there.
