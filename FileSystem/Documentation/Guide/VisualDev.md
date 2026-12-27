# Visual Dev

Visual Dev writes, builds, runs and debugs applications for TediOS, in TediOS. It is in the menu *Tools*, and has two parts:

| Part | What it is |
|---|---|
| `\Apps\VisualDev\VisualDev.bxe` | The form: the project at the left, the files in tabs, and the output at the bottom |
| `\Apps\Utility\VdBuild.bxe` | [`vdbuild`](#vdbuild): builds a project. Visual Dev starts it, and a batch file can too |

The compilers are [`gcc` and `g++`](../Libraries/GCC.md), and [`nasm`](../Libraries/Nasm.md) for assembly. The headers and libraries are those of [the SDK](SDK.md), in `\Development`, without any settings.
[`clangd`](../Libraries/Clangd.md) knows what can come [next in the code](#completing-code), [what is wrong](#errors-while-typing) in it, and where a name is [defined](#going-to-a-definition).
Compiling C++ needs memory: give a virtual machine 1 GB or more.

## The first application

1. *File*, *New project...*, and choose *Application with forms*. It gets a directory with its name, normally in `C:\Projects`.
2. F7 builds it. The messages are in *Build*, at the bottom.
3. F5 builds what has changed and starts it. What it prints with `printf()` is in *Debug*.
4. F9 sets a breakpoint in the line with the cursor. The next F5 stops there, see [Debugging](#debugging).

After an error, F4 goes to its line. A double click on a message does that too. The lines with errors have a red mark at the left, and those with
warnings a yellow one.

`visualdev <file>` opens a project or a file. Without one it opens the last project, with the tabs that it had.

## Keys

They are those of Visual C++ 6.0. F1 displays them.

| Key | What it does |
|---|---|
| F7 | Build: compiles what has changed, and links |
| Ctrl+F7 | Compiles only this file |
| Ctrl+Break | Stops the build. While something is debugged: stops the application where it is |
| F4, Shift+F4 | The next and previous error, or the next line that *Find in Files* found |
| Ctrl+F5 | Execute: builds, and starts the application on its own, without the debugger |
| F5 | Go: builds, and debugs the application. When it has stopped, it continues |
| Shift+F5, Ctrl+Shift+F5 | Terminates the application. With Ctrl it is started again |
| F9, Ctrl+Shift+F9 | Sets or removes a breakpoint, removes all of them |
| F10, F11 | Step over a line, or into the function that it calls. When nothing runs, they start the application and stop at its first line |
| Shift+F11 | Step out: until the function has returned |
| Ctrl+F10 | Run to the cursor |
| Shift+F9 | [QuickWatch](#values) |
| Alt+F7 | The settings of the project |
| Alt+0, Alt+2 | The project and the output. Again hides it |
| Shift+F7 | A form in the [designer](Forms.md#the-designer), or as text |
| Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Shift+S | A new file, open, save, save all |
| Ctrl+Shift+N, Ctrl+Shift+O | A new project, another project |
| Ctrl+Tab, Ctrl+F6 | The next tab. With Shift the previous one |
| Ctrl+F4 | Closes the tab. The middle mouse button on a tab does that too |
| Ctrl+F | Find, with the word at the cursor |
| F3, Shift+F3 | The next and previous one |
| Ctrl+F3, Ctrl+Shift+F3 | The next and previous place of the word at the cursor |
| Ctrl+H | Replace |
| Ctrl+Shift+F | Find in Files: all files of the project, and the headers of the SDK if you want |
| Ctrl+G | Go to a line |
| Ctrl+] | The matching brace |
| F12, or Ctrl and a click | Goes to where the name is [defined](#going-to-a-definition) |
| Ctrl+F12 | Goes to where it is declared |
| Ctrl+-, Ctrl+Shift+- | Back to where you jumped from, and forward again |
| Ctrl+F2 | Sets or removes a bookmark, a blue mark |
| F2, Shift+F2, Ctrl+Shift+F2 | The next bookmark, the previous one, remove all |
| Ctrl+Shift+G | Opens the header of the `#include` in this line |
| Ctrl+Space | [Completes the word](#completing-code), or displays what can come here |
| Ctrl+Shift+Space | Displays the [parameters](#parameters) of the call that the cursor is in |
| Ctrl+L, Ctrl+Shift+L | Cuts or deletes the line |
| Ctrl+U, Ctrl+Shift+U | Lower or upper case, of what is selected |

Enter keeps the indentation, with a tab more after a `{`. A `}` gets the indentation of the line with its `{`.

## Completing code

While you type C or C++, a list under the cursor has the names that fit: variables, members, functions, types, macros and keywords, with their type or parameters at the
right. It comes after a letter, and after `.`, `->` and `::`. In an `#include` it has the headers. There is none in comments, texts and numbers.

| Key | What it does |
|---|---|
| Up, Down, Page Up, Page Down | Selects another name |
| Enter, Tab, a double click | Puts it in. When the word is there already, Enter makes a new line |
| `(` `[` `.` `;` `,` `)` | After a `.`, `->` or `::` they put it in too, when it starts with what you typed |
| Esc | Closes the list |
| Ctrl+Space | Opens it at any place. When only one name fits, it is put in without a list |

Capitals do not matter, and not all letters have to be there: `hl` finds `HelloLabel`. For a pointer, a `.` becomes `->` with the name that you choose.

It knows the headers, defines and options of the project, also right after they are changed, and what is in other tabs and not saved yet. A file that is in no project,
or has no name yet, is C++17 with the headers of the SDK.

*View*, *Complete while typing* turns it off, also for the [parameters](#parameters). Ctrl+Space and Ctrl+Shift+Space still work then. When `clangd` is not installed, the status bar says so while you type. The names come from `clangd`, which runs next to Visual Dev and takes more than 100 MB. It starts
with the first file of C or C++. Reading the headers of a file for the first time takes up to half a second. Files of more than 4 MB are not completed.

### Parameters

After the `(` of a call, its parameters are over the line, and the one that you are typing has a color. Under them is the comment of the function, if it has one directly
before it. It is there until the cursor leaves the call, and can be there together with the list. It also comes for the `{` of a constructor and the `<` of a template.

When there are more functions with the same name, it says *1 of 3*. Down and Up select another one, and so does a click on it. Only those that fit what is typed already are there.
When none does, for example with too many parameters, there is no hint. Esc closes it, and Ctrl+Shift+Space opens it again.

### Errors while typing

Half a second after the last key, what is wrong gets a wavy line: red for an error, yellow for a warning. Rest the mouse on it to read why. With the cursor in it, the reason is in the
status bar too. No build is needed for that, and nothing has to be saved: a change in a header counts for the other tabs at once.

The options are those of the [project](#the-settings), also the warnings that you turn on or off with `-W`. It is `clang` that reads the code here, and `gcc` that builds it, so in rare cases
one of them does not like what is fine for the other. The bars at the left of the lines, F4 and the output are always from the last build.

*View*, *Errors while typing* turns it off. When *Complete while typing* and *Descriptions at the mouse* are off too, `clangd` does not run until you press
Ctrl+Space or F12.

### Descriptions at the mouse

Rest the mouse on a name to see what it is: how it is declared, the class that it is in, and its comment: the one before it, or behind it in the same line. There is more when `clangd` knows it: the value of a constant
or a macro, the size of a class, where a member is in its class, and the real type of an `auto` or a `typedef`. Where there is a wavy line, you see what is wrong instead.

*View*, *Descriptions at the mouse* turns it off. While something is debugged, variables have their [values](#values) there, also without it.

## Going to a definition

F12 goes to the definition of the name at the cursor: a function, a class, a variable, a macro, or the file of an `#include`. With Ctrl down, a name under the mouse is underlined, and a
click goes there. On the definition itself, F12 goes to the declaration in the header, and back. Ctrl+F12 always goes to the declaration.

The function can be in any file of the project, also in one that is not open. The first time in another file takes a moment longer: `clangd` reads up to 8 files that have the name in
them. The functions of TediOS are only declared in the SDK, so F12 goes to their header. When there is more than one place, all of them are in *Find in Files*, and F4 goes to the next one.

Ctrl+- goes back to where you were, also after F4, a line number or the header of an `#include`. Ctrl+Shift+- goes forward again.

## Debugging

F5 starts the application with the debugger. A click at the left of a line, or F9, sets a breakpoint: a red circle. The application stops before it executes that
line, and Visual Dev comes to the front with a yellow arrow at it. A breakpoint in a line without code moves to the next one that has some. They can be
set and removed at any time, also while the application runs, and they stay with the project.

An application also stops when it does something wrong, like writing to a pointer that is `NULL`, and when `abort()` is called or nothing catches an exception. Then
the line that did it is there, with all values. Continuing terminates it.

The steps go over functions without source, and over those of the C++ library: F11 on a line with `std::vector` goes to the next function of your own.

At the right of the output, these are displayed while something is debugged:

| Tab | What is in it |
|---|---|
| *Variables* | The parameters and variables of the function, and `this` |
| *Watch* | Expressions of your own. Type one in the last row. Del removes one. They stay with the project |
| *Call Stack* | The functions that called each other. A double click on one goes to its line, with a green arrow, and displays its variables |
| *Threads* | All threads, and where they are. A double click displays the call stack of one |

**Build with *Optimize* on *none* for debugging.** The projects of the templates have that. In an optimized application the steps jump, since its code is in another order, and
variables that are only in registers often have no value. *Debug information* has to be on, which it is unless you turn it off.

A console application runs in a form of its own, with its input and output. The text of an application with forms is in *Debug*.

### Values

While the application is stopped, rest the mouse on a variable to see its value and its type. On a member it is that of the whole `pForm->Items[iItem].iWidth` before
it. A calculation has a value when it is selected and the mouse rests on it. The variables are those of the function that the arrow is in: choose another one in *Call Stack*
to see its variables. In other functions only global and static variables have a value. Everything else still has its [description](#descriptions-at-the-mouse).

A `+` opens what is in an object, an array, or what a pointer points to. A value that has changed since the last stop is red. A double click on a value changes it.

Shift+F9 opens QuickWatch, with what is at the cursor, or what is selected. Recalculate, or Enter, displays the value of another expression, and *Add watch* keeps
it. An expression has:

| What | Example |
|---|---|
| Variables, members, elements | `pForm->Items[iItem].iWidth`, `*pNext`, `&Position` |
| Names with a namespace or class | `Shapes::iCount`, `Color::Red` |
| Calculations and comparisons | `(iEnd - iStart) / 2`, `pName == 0 && iCount > 5` |
| Another type | `(Circle *)pShape`, `sizeof(Node)` |
| Registers | `$rax`, `$rsp` |
| How it is displayed, at the end | `uFlags,x` for hexadecimal, `pNumbers,10` for the first 10 things that a pointer points to |
| A change, only in QuickWatch | `iCount = 5` |

It can not call functions, so neither `Name.size()` nor operators of classes work. `std::string` and `std::vector` are displayed as what is in them, other classes of the C++
library as they are inside.

## Building

- A build first saves all files that have a name.
- A console application gets a form of its own, which stays until a key is pressed. That is also the case with F5: it can ask for input there.
- The linker can not replace an application that runs. Visual Dev asks to stop it when it started it.
- A file that another application changed is read again. If it has changes here too, Visual Dev asks.

## The project pane

The right button adds, renames and removes files and folders. **Removing a file only takes it out of the project**: it stays on the disk. Del does the same.
*Delete the file* also moves it to the [Trash Bin](Desktop.md#the-trash-bin) and closes its tab. It only asks when the file has changes that are not saved, or can not go there.
Renaming a file also renames it on the disk. Its tab stays open, with its breakpoints and what was not saved. The
folders are only there: they are no directories. A file can be dragged to another one.

The files that Visual Dev makes are below the one that they are made from: `MainFormDesign.h` and `MainFormDesign.cpp` below `MainForm.form`, and `Resources.h` and
`Resources.cpp` below `Resources.yaml`. The "+" displays them, and a double click opens them. They can not be changed, renamed or deleted there, because they are written again.

## The settings

| Page | What is in it |
|---|---|
| *General* | The name, the output file, the directory for the objects, and the arguments that the application gets |
| *C/C++* | The directories with headers, the defines, more options, the standard of C++, and how to optimize |
| *Link* | Libraries of your own, the directories that they are in, and more options |

An output that ends in `.bxl` makes a library, which applications load when they start. To use one:

- *Header directories* has the directory with its header.
- *Libraries* has its name without the end, like `MYLIB` for `MYLIB.BXL`, and *Directories with libraries* the place where it is.
- The library must be next to the application when it runs, or in `\System\Libraries`.

All [libraries of TediOS](../Libraries/README.md) are there without any setting, except those for games: add `GAME`, `GAME3D` or `CARDS` to *Libraries*. An application only gets those that it uses.

## The forms

What is on a form is in a file like `MainForm.form`, and Visual Dev makes the class `MainFormDesign` from it, from which yours inherits. *Project*, *Add new form...* makes
a new one. It opens in a [designer](Forms.md#the-designer), where you put the controls, menus and tool bars on it with the mouse, and a double click on one writes the function for its event. See [Forms](Forms.md).

## The resources

*Project*, *Resources...* has the pictures, strings and other files that are compiled into the application, and its icon. A double click on `Resources.yaml` in the pane opens
it too, and *Open as text* there opens the file itself. See [Resources](Resources.md).

## The project file

The `.vdproj` file is JSON. Paths are from its directory, with `/`:

```json
{
  "name": "Hello",
  "output": "Bin/Hello.bxe",
  "intermediate": "Obj",
  "headers": ["Include", "../Shared/Include"],
  "arguments": "",
  "compiler": {
    "standard": "gnu++17",
    "optimize": "speed",
    "warnings": true,
    "debug": true,
    "defines": ["DEBUG", "SIZE=10"],
    "options": ""
  },
  "linker": {
    "libraries": [],
    "directories": [],
    "options": ""
  },
  "layout": [
    {
      "folder": "Source Files",
      "files": [
        "Source/Main.cpp"
      ]
    },
    {
      "folder": "Header Files",
      "files": []
    }
  ]
}
```

| Name | What it is | Without it |
|---|---|---|
| `name` | The name of the project | That of the file |
| `output` | The application (`.bxe`) or library (`.bxl`) | The name with `.bxe`, next to the project |
| `intermediate` | The directory for the objects. It can always be deleted | `Obj` |
| `headers` | Where `#include` looks, besides the SDK | None |
| `arguments` | For running it | None |
| `compiler.standard` | `-std`, for C++ | `gnu++17` |
| `compiler.optimize` | `none`, `speed` or `size` | `speed` |
| `compiler.warnings` | `-Wall` | `true` |
| `compiler.debug` | `-g`: information for the debugger. Also `-femit-class-debug-always` for C++, so that it knows what is in a `Form`, and `-g -F dwarf` for `nasm` | `true` |
| `compiler.defines` | `NAME` or `NAME=value`. For `nasm` too | None |
| `compiler.options`, `linker.options` | As they are typed. Not for `nasm` | None |
| `linker.libraries`, `linker.directories` | `-l` and `-L` | None |
| `layout` | The folders of the pane, with their files | None |

The end of a file says what happens to it: `.cpp`, `.cc` and `.cxx` are C++, `.c` is C, `.s` is assembly for `as`, and `.asm` is for `nasm`. The others are not
compiled, except [`Resources.yaml`](Resources.md) and [`.form`](Forms.md) files. Visual Dev writes the whole file again when something changes, so other names in it are lost.

## vdbuild

```
vdbuild [project.vdproj] [/rebuild | /clean | /compile <file>]
```

Without a project, it is the only one in the current directory. The exit code is 0, or 1 after an error, so `vdbuild Hello.vdproj && Bin\Hello` works.

- It compiles a file when the file, a header that it includes, or the command has changed. It links when an object, the settings or a library has changed.
- Several files are compiled at the same time: one on each CPU, but only as many as there is memory for, 256 MB for each. After an error the others are still compiled, so that you see all errors at once.
- `/clean` deletes the objects and the output, and nothing else.

## Templates

Each directory in `\Apps\VisualDev\Templates` is a kind of project in *New project*. It has a `Project.vdproj`, with three more names: `title`, `description` and
`order`, the place in the list. The files in its `layout` are copied, and `$name$` in them becomes the name of the project. In the name of a file
that is `$name$` in the `layout`, and `_name_` on the disk.

## In the source

`Source\Apps\VisualDev`, in the [repository](Building.md#the-repositories) `TediOS-VisualDev`:

| Directory | What is in it |
|---|---|
| `Project` | `Project`: reads and writes the `.vdproj` file. `ResourceFile`: the same for `Resources.yaml`, and makes the code from it. `FormFile`: the same for a form, with the properties of `ControlTypes`. Both applications compile them |
| `Compiler` | `ProjectBuilder`. It uses the library [BuildTools](../Libraries/BuildTools.md), which runs compilers and knows what has changed |
| `IDE` | `CodeServer` talks to `clangd`, and `CodeCompletion` decides when to ask it and what a choice does. The parameters are in `CodeParameters.cpp`, the errors in `CodeProblems.cpp`, the definitions in `CodeDefinition.cpp`, and the descriptions in `CodeHover.cpp`. Each dialog is a form with its own files, like `FindDialog.form`, and `IconForm` copies the icons to the project. `FormDesigner` displays a form, with `DesignSurface`, where the mouse works, `DesignControls`, which makes the controls, and `PropertyPane`. `MainForm`, in six files, `CodeEditor` (a [ScintillaEditor](../Controls/ScintillaEditor.md)), `OutputPane`, `DebugPane`, `ValueList` and `ProjectPane` |

The debugger is the library [Debugger](../Libraries/Debugger.md) of `TediOS-System`.

To try a change without a new image, run `fileserv` on TediOS, which displays its address, and this on Windows:

```bat
BuildAndCopy.bat 192.168.1.50
```

It builds Visual Dev and copies what has changed. If the libraries there are not those that it was built with, Visual Dev could not start: it says so and
copies nothing. It keeps templates that are not the same there: `-y` after the address replaces them. A Visual Dev that is open stays the old one until it is started again. The address can also be in
`TEDIOS_SERVER`, and the password of `fileserv` in `TEDIOS_PASSWORD`.

Its settings and the list of recent projects are in `\Apps\VisualDev`. The tabs that were open, the breakpoints and the watches are in the directory for the objects.
