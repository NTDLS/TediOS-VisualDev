# Visual Dev

Visual Dev writes, builds, runs and debugs applications for TightOS, in TightOS. `VisualDev-Setup.bxe` installs it, with the compilers, clangd and the SDK,
to `\Apps\VisualDev`. It is then in the menu *Development*, and has two parts. Restart TightOS once, so that the compilers are in `PATH`.

| Part | What it is |
|---|---|
| `\Apps\VisualDev\VisualDev.bxe` | The form: the Solution Explorer at the left, the files in tabs, and the Error List and the output at the bottom |
| `\Apps\VisualDev\VdBuild.bxe` | [`vdbuild`](#vdbuild): builds a project or a solution. Visual Dev starts it, and a batch file can too |

The compilers are [`gcc` and `g++`](../Libraries/GCC.md), and [`nasm`](../Libraries/Nasm.md) for assembly. The headers and libraries are those of [the SDK](SDK.md), in `\Apps\VisualDev\Development`, without any settings.
[`clangd`](../Libraries/Clangd.md) knows what can come [next in the code](#completing-code), [what is wrong](#errors-while-typing) in it, and where a name is [defined](#going-to-a-definition).
Compiling C++ needs memory: give a virtual machine 1 GB or more.

## The first application

1. *File*, *New project...*, and choose *Application with forms*. It gets a directory with its name, normally in `C:\Projects`.
2. Ctrl+Shift+B builds it. The messages are in *Output*, at the bottom, and what is wrong in the *Error List*.
3. F5 builds what has changed and starts it. What it prints with `printf()` is in *Debug*.
4. F9 sets a breakpoint in the line with the cursor. The next F5 stops there, see [Debugging](#debugging).

After an error, F8 goes to its line. A double click in the *Error List* or on a message does that too. The lines with errors have a red mark at the left, and those with
warnings a yellow one.

`visualdev <file>` opens a solution, a project or a file. Without one it opens the last solution, with the tabs that it had.

## The panes

The Solution Explorer and the panel at the bottom can be collapsed, to have more room for the files:

| Pane | Collapsing | Opening again |
|---|---|---|
| The Solution Explorer | The button at the right of its title | The button that stays at the left, or Ctrl+Alt+L |
| The bottom: *Error List*, *Output*, *Debug*, *Find in Files* | The button at the right of the tabs | A click on a tab, which stay, or the button |

A build, a search and the other things that show something at the bottom open it. So does the debugger, for its values, and it collapses again when the debugging ends. What is collapsed
stays so the next time. A splitter changes the size of a pane that is open.

A right click in the panel at the bottom has two items for the tab that is displayed:

| Item of the menu | What it does |
|---|---|
| *Copy* | Puts the selected text on the clipboard, or all of the tab without a selection. In the *Error List* these are rows, a line each, as the compiler writes them. Ctrl and Shift select more of them |
| *Clear* | Empties the tab. Clearing the *Error List* also removes the red and other marks at the left of the lines |

## Solutions and projects

A **project** makes one application or library. It is a directory with a `.vdproj` file, and [every file in it](#the-solution-explorer) belongs to it. A **solution** is a `.vdsln` file with
the list of its projects, which can be anywhere below or beside it. A project can be in several solutions, and it can be opened without one: then it is a solution with one project,
which gets a file when you add a second one.

The two lists in the toolbar say what is built and what runs:

| List | What it is |
|---|---|
| The first | The [configuration](#the-properties) of all projects: *Debug* for finding errors, *Release* for others to use |
| The second | The startup project, which is bold in the Solution Explorer. F5 runs and debugs it. There is only one at a time |

*Build solution* builds all projects. F5 builds only the startup project, and the projects whose libraries it uses. When a project names the library of another one in *Libraries*, that one
is always built first.

*File*, *New project...* makes a project, and a solution for it or a place in the one that is open. *Blank solution* makes only a solution.
*Project*, *Add existing project...* takes one that is there already.

The applications of TightOS and its games have them too: `Source\Apps\Apps.vdsln` and `Source\TestApps\TestApps.vdsln` in `TightOS-System`, and `Source\Apps\Games.vdsln` in `TightOS-Games`.
Open one of them after you have [the source](Building.md#in-tightos) on the disk. The [same projects](Building.md#the-project-of-an-application) are built on Windows.

## Keys

They are those of Visual Studio. F1 displays them.

| Key | What it does |
|---|---|
| Ctrl+Shift+B, F7 | Builds the solution: compiles what has changed, and links |
| Ctrl+B | Builds only the project that is selected, or that of the file |
| Ctrl+F7 | Compiles only this file |
| Ctrl+Break | Stops the build. While something is debugged: stops the application where it is |
| F8, Shift+F8 | Also F4 and Shift+F4: the next and previous error, or the next line that *Find in Files* found |
| Ctrl+F5 | Builds the startup project, and starts it on its own, without the debugger |
| F5 | Builds the startup project, and debugs the application. When it has stopped, it continues |
| Shift+F5, Ctrl+Shift+F5 | Terminates the application. With Ctrl it is started again |
| F9, Ctrl+Shift+F9 | Sets or removes a breakpoint, removes all of them |
| F10, F11 | Step over a line, or into the function that it calls. When nothing runs, they start the application and stop at its first line |
| Shift+F11 | Step out: until the function has returned |
| Ctrl+F10 | Run to the cursor |
| Shift+F9 | [QuickWatch](#values) |
| Alt+F7, Alt+Enter | The [properties](#the-properties) of the project |
| Ctrl+Alt+L, Ctrl+Alt+O | The Solution Explorer and the output. Again collapses it |
| Ctrl+; | Searches in the Solution Explorer |
| Ctrl+Shift+A, Shift+Alt+A | Adds a new file, or one that is there already |
| Shift+F7 | A form in the [designer](Forms.md#the-designer), or as text |
| Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Shift+S | A new file, open, save, save all |
| Ctrl+Shift+N, Ctrl+Shift+O | A new project, another project or solution |
| Ctrl+Tab, Ctrl+F6 | The next tab. With Shift the previous one |
| Ctrl+F4 | Closes the tab. The middle mouse button on a tab does that too |
| Ctrl+F | Find, with the word at the cursor |
| F3, Shift+F3 | The next and previous one |
| Ctrl+F3, Ctrl+Shift+F3 | The next and previous place of the word at the cursor |
| Ctrl+H | Replace |
| Ctrl+Shift+F | Find in Files: all files of the solution, one project or the open files, and the headers of the SDK if you want |
| Ctrl+G | Go to a line |
| Ctrl+] | The matching brace |
| F12, or Ctrl and a click | Goes to where the name is [defined](#going-to-a-definition) |
| Ctrl+F12 | Goes to where it is declared |
| Ctrl+-, Ctrl+Shift+- | Back to where you jumped from, and forward again |
| Ctrl+K, Ctrl+C | Makes comments of the selected lines. Ctrl+K, Ctrl+U makes code of them again |
| Ctrl+D | Copies the line, or what is selected |
| Alt+Up, Alt+Down | Moves the selected lines |
| Ctrl+F2, or Ctrl+K, Ctrl+K | Sets or removes a bookmark, a blue mark |
| F2, Shift+F2, Ctrl+Shift+F2 | The next bookmark, the previous one, remove all. Also Ctrl+K and then Ctrl+N, Ctrl+P or Ctrl+L |
| Ctrl+Shift+G | Opens the header of the `#include` in this line |
| Ctrl+Space | [Completes the word](#completing-code), or displays what can come here |
| Ctrl+Shift+Space | Displays the [parameters](#parameters) of the call that the cursor is in |
| Ctrl+L, Ctrl+Shift+L | Cuts or deletes the line |
| Ctrl+U, Ctrl+Shift+U | Lower or upper case, of what is selected |

Enter keeps the indentation, with a tab more after a `{`. A `}` gets the indentation of the line with its `{`.

The boxes at the left of the text close and open a block. Files of the usual languages have colors, by their extension: C++, C#, JSON, YAML, SQL, batch files, HTML, CSS, JavaScript, XML,
Python, Markdown and [many others](../Controls/ScintillaEditor.md#languages-and-colors).

## Options

*Tools*, *Options* has what you can choose for yourself. The example in it changes at once, and OK uses it for all files that are open.

| Page | What is there |
|---|---|
| Text editor | The font and its size, also for the output, the size of a tab, spaces in place of tabs, a line at a column, line numbers, the boxes that close blocks, the color of the current line, word wrap, and how spaces, tabs and the indentation are displayed |
| Code | [Completing](#completing-code), [errors](#errors-while-typing) and [descriptions](#descriptions-at-the-mouse), and whether the spaces at the end of lines are removed when a file is saved |
| Environment | Opening the last solution at the start, and when the output and the Error List are displayed |

*System* as the font or the size is that of all of TightOS, from *Display*. Only fonts with a fixed width are in the list. *Defaults* sets everything back.
YAML files and forms always get spaces, two for each level, because they can not have tabs. A makefile always gets tabs. Spaces at the end of a line stay in Markdown, where they mean something.
Some of the options are in the menu *View* too.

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

*View*, *Complete while typing* turns it off, also for the [parameters](#parameters). Ctrl+Space and Ctrl+Shift+Space still work then. When `clangd` is not installed or can not start, the status bar says why while you type, and the output too. The names come from `clangd`, which runs next to Visual Dev and takes more than 100 MB. It starts
with the first file of C or C++. Reading the headers of a file for the first time takes up to half a second. Files of more than 4 MB are not completed.

### Parameters

After the `(` of a call, its parameters are over the line, and the one that you are typing has a color. Under them is the comment of the function, if it has one directly
before it. It is there until the cursor leaves the call, and can be there together with the list. It also comes for the `{` of a constructor and the `<` of a template.

When there are more functions with the same name, it says *1 of 3*. Down and Up select another one, and so does a click on it. Only those that fit what is typed already are there.
When none does, for example with too many parameters, there is no hint. Esc closes it, and Ctrl+Shift+Space opens it again.

### Errors while typing

Half a second after the last key, what is wrong gets a wavy line: red for an error, yellow for a warning. Rest the mouse on it to read why. With the cursor in it, the reason is in the
status bar too. No build is needed for that, and nothing has to be saved: a change in a header counts for the other tabs at once.

The options are those of the [project](#the-properties), also the warnings that you turn on or off with `-W`. It is `clang` that reads the code here, and `gcc` that builds it, so in rare cases
one of them does not like what is fine for the other. The bars at the left of the lines, F8, the *Error List* and the output are always from the last build.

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
them. The functions of TightOS are only declared in the SDK, so F12 goes to their header. When there is more than one place, all of them are in *Find in Files*, and F8 goes to the next one.

Ctrl+- goes back to where you were, also after F8, a line number or the header of an `#include`. Ctrl+Shift+- goes forward again.

## Debugging

F5 starts the application with the debugger. A click at the left of a line, or F9, sets a breakpoint: a red circle. The application stops before it executes that
line, and Visual Dev comes to the front with a yellow arrow at it. A breakpoint in a line without code moves to the next one that has some. They can be
set and removed at any time, also while the application runs, and they stay with the solution.

An application also stops when it does something wrong, like writing to a pointer that is `NULL`, and when `abort()` is called or nothing catches an exception. Then
the line that did it is there, with all values. Continuing terminates it.

The steps go over functions without source, and over those of the C++ library: F11 on a line with `std::vector` goes to the next function of your own.

At the right of the output, these are displayed while something is debugged:

| Tab | What is in it |
|---|---|
| *Variables* | The parameters and variables of the function, and `this` |
| *Watch* | Expressions of your own. Type one in the last row. Del removes one. They stay with the solution |
| *Call Stack* | The functions that called each other. A double click on one goes to its line, with a green arrow, and displays its variables |
| *Threads* | All threads, and where they are. A double click displays the call stack of one |

**Choose *Debug* in the toolbar for debugging.** *Release* has no information for the debugger, so breakpoints and steps do not work there. When it has some and is optimized, the steps
jump, since its code is in another order, and variables that are only in registers often have no value.

The libraries of TightOS have that information in its [Debug build](Building.md#release-and-debug). There, *Step Into* also goes into `Forms`.

A console application runs in a form of its own, with its input and output. The text of an application with forms is in *Debug*.

### Values

While the application is stopped, rest the mouse on a variable to see its value and its type. On a member it is that of the whole `pForm->Items[iItem].iWidth` before
it. A calculation has a value when it is selected and the mouse rests on it. The variables are those of the function that the arrow is in: choose another one in *Call Stack*
to see its variables. In other functions only global and static variables have a value. Everything else still has its [description](#descriptions-at-the-mouse).

For an object, an array or a pointer, move the mouse from the variable to its value and click on the `+` there: it opens what is in it, as deep as you like. It closes when
the mouse leaves it, with Esc, and with the next step.

In the lists too, a `+` opens what is in an object, an array, or what a pointer points to. A value that has changed since the last stop is red. A double click on a value changes it.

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
- With several projects, each line of the output starts with the number of its project, like `2>`. The last line says how many were built, failed, had no changes, or were left out because
  a library that they need has failed.
- Each project has its own directory for each configuration, so changing between *Debug* and *Release* does not compile everything again.
- A console application gets a form of its own, which stays until a key is pressed. That is also the case with F5: it can ask for input there.
- The application starts in the directory of its project.
- The linker can not replace an application that runs. Visual Dev asks to stop it when it started it.

The *Error List* has the errors and warnings, with their project, file and line. A click on the name of a column sorts them. The check boxes hide the errors or the warnings, and the list
at the left has only those of the current project or file. After a build with errors it is displayed by itself, unless you turn that off in the [options](#options).

## The Solution Explorer

Above its search box are two buttons: one selects the file of the current tab in the tree (*Find the current file*), and one closes all projects and directories (*Collapse all*).

It has **all files that are in the directory of a project**, and compiles those that are sources. There is no list of them: a file that you, another application or an assistant over
[MCP](McpServ.md) puts there is in the project a second later, and one that is deleted is gone. A file that is open and has no changes here is read again. If it has changes, Visual Dev asks.

What does not belong to it is ignored: `Bin`, `Obj`, `.git`, `.vs`, `*.bak` and `*.vduser`, or what the [properties](#the-properties) of the project say. The solution has a list too,
for all of its projects.

| Item of the menu | What it does |
|---|---|
| *Add* | A new file or form, an existing one or a new directory, in the directory that is selected. A file of another place is copied, or stays there and the project gets a link to it |
| *Exclude from the build* | The file or directory stays there, in gray, but is not compiled |
| *Compile*, *Build*, *Rebuild*, *Clean* | Only this file or project |
| *Set as startup project* | F5 runs it from now on |
| *Rename* | F2: on the disk too. Its tab stays open, with its breakpoints and what was not saved |
| *Delete* | Del: moves it to the [Trash Bin](Desktop.md#the-trash-bin), after a question |
| *Remove from the solution*, *Remove from the project* | For a project and a link. The files stay on the disk |

A file or directory that is dragged to another directory moves there, also to another project. The box above the tree displays only the files with the text that you type, and Esc
displays all again.

The files that Visual Dev makes are below the one that they are made from: `MainFormDesign.h` and `MainFormDesign.cpp` below `MainForm.form`, and `Resources.h` and
`Resources.cpp` below `Resources.yaml`. The "+" displays them, and a double click opens them. They can not be changed, renamed or deleted there, because they are written again.

A project whose file is missing or has a mistake is gray, with *(unavailable)*. The others work without it.

## The properties

The list at the top has the configurations of the project. The first page is for the one that is chosen there, the others are for all of them. *New* makes a copy of it with another name.

| Page | What is in it |
|---|---|
| *Configuration* | The output file, how to optimize, the information for the debugger, and more defines and options |
| *General* | The name, the directory for the objects, the arguments that the application gets, and whether it is a part of TightOS |
| *Compiler* | The directories with headers, the defines, more options, the standard of C++, and the warnings |
| *Linker* | Libraries of your own, the directories that they are in, and more options |
| *Files* | What is ignored, what is displayed but not compiled, and the links |

An output that ends in `.bxl` makes a library, which applications load when they start. To use one:

- *Header directories* has the directory with its header.
- *Libraries* has its name without the end, like `MYLIB` for `MYLIB.BXL`, and *Directories with libraries* the place where it is.
- The library must be next to the application when it runs, or in `\System\Libraries`.

All [libraries of TightOS](../Libraries/README.md) are there without any setting, except those for games: add `GAME`, `GAME3D` or `CARDS` to *Libraries*. An application only gets those that it uses.

## The forms

What is on a form is in a file like `MainForm.form`, and Visual Dev makes the class `MainFormDesign` from it, from which yours inherits. *Project*, *Add new form...* makes
a new one. It opens in a [designer](Forms.md#the-designer), where you put the controls, menus and tool bars on it with the mouse, and a double click on one writes the function for its event. The function goes in the `.cpp` with the name of the form, or, without one, in the file of the project that has the class, like `Entry.cpp`. A control without a size, like a label without a text, is shown as a small dotted frame that can be clicked. See [Forms](Forms.md).

## The resources

*Project*, *Resources...* has the pictures, strings and other files that are compiled into the application, and its icon. A double click on `Resources.yaml` in the pane opens
it too, and *Open as text* there opens the file itself. See [Resources](Resources.md).

## The project file

The `.vdproj` file is JSON. Paths are from its directory, with `/`:

```json
{
  "name": "Hello",
  "headers": ["Include", "../Shared/Include"],
  "compiler": {
    "standard": "gnu++17",
    "warnings": true,
    "defines": ["SIZE=10"]
  },
  "linker": {
    "libraries": ["MYLIB"],
    "directories": ["../MyLib/Bin/Release"]
  },
  "ignore": ["Bin/", "Obj/", "*.log"],
  "exclude": ["Source/Old/"],
  "configurations": [
    {
      "name": "Debug",
      "output": "Bin/Debug/Hello.bxe",
      "optimize": "none",
      "debug": true,
      "defines": ["DEBUG"]
    },
    {
      "name": "Release",
      "output": "Bin/Release/Hello.bxe",
      "optimize": "speed",
      "debug": false
    }
  ]
}
```

| Name | What it is | Without it |
|---|---|---|
| `name` | The name of the project | That of the file |
| `system` | It is built like TightOS itself: headers are `"Common/Forms/Forms.h"`, from the source, and it has the `ApplicationMain()`, the options and the libraries of [an application of TightOS](Building.md#the-project-of-an-application). The source of `TightOS-System` has to be above it, or next to one of the directories above it | `false` |
| `intermediate` | The directory for the objects. Each configuration has its own in it | `Obj` |
| `arguments` | What the application gets when it is run from here | None |
| `headers` | Directories in which `#include` looks | None. `Source`, and those of the SDK, are always there |
| `compiler` | `standard` of C++, `warnings`, and for all configurations `defines` and `options` | `gnu++17`, and with warnings |
| `linker` | `libraries`, the `directories` that they are in, and `options` | Only what is in the SDK |
| `ignore` | What is not displayed and not compiled | `Bin/`, `Obj/`, `.git/`, `.vs/`, `*.bak` and `*.vduser` |
| `exclude` | What is displayed, but not compiled | None |
| `links` | Files outside of the directory that belong to it | None |
| `configurations` | Each has a `name`, and with only its own values `output`, `optimize` (`none`, `speed` or `size`), `debug`, `defines`, `compilerOptions` and `linkerOptions` | *Debug* and *Release*, which build `Bin/<Configuration>/<Name>.bxe` |

A pattern in `ignore` and `exclude` is the name of a file or directory at any place, like `*.log`, or with a `/` a path from the project. With a `/` at the end it is only for directories.

The end of a file says what happens to it: `.cpp`, `.cc` and `.cxx` are C++, `.c` is C, `.s` is assembly for `as`, and `.asm` is for `nasm`. The others are not
compiled, except [`Resources.yaml`](Resources.md) and [`.form`](Forms.md) files. Visual Dev writes the whole file again when something changes, so other names in it are lost.

A `.vdsln` file has the projects, and what all of them ignore. Its name is that of the file:

```json
{
  "projects": [
    "Hello/Hello.vdproj",
    "MyLib/MyLib.vdproj"
  ],
  "ignore": ["*.tmp"]
}
```

Next to it, or next to the project when there is no solution, a `.vduser` file has what is only for you: the configuration, the startup project, the tabs, the breakpoints, the watches and
the open directories. It does not belong in git.

## vdbuild

```
vdbuild [file.vdsln | file.vdproj] [options]
```

Without a file, it is the only solution in the current directory, or else the only project. The exit code is 0, or 1 after an error, so `vdbuild Hello.vdproj && Bin\Debug\Hello` works.

| Option | What it does |
|---|---|
| `/configuration <name>`, `/c` | Like `Release`. Without it, the first one of the projects, which usually is *Debug* |
| `/project <name>`, `/p` | Only this project of the solution, and those whose libraries it uses. More than one is possible |
| `/rebuild` | Compiles everything again |
| `/clean` | Deletes what was built |
| `/compile <file>` | Compiles only this file, and does not link |
| `/list` | Displays the projects and their configurations, and builds nothing |
| `/optimize <none, speed or size>` | This and the next ones are for this build, instead of what the projects say |
| `/debug <on or off>` | Information for the debugger |
| `/warnings <on or off>` | All that are usually useful |
| `/define <NAME[=value]>` | Besides the others. More than one is possible |
| `/option <option>` | For the compiler, like `-march=native`. More than one is possible |
| `/output <directory>` | Where the applications and libraries go |

- It compiles a file when the file, a header that it includes, or the command has changed. It links when an object, the settings or a library has changed.
- Several files are compiled at the same time: one on each CPU, but only as many as there is memory for, 256 MB for each. After an error the others are still compiled, so that you see all errors at once.
- `/clean` deletes the objects and the output, and nothing else.

```bat
vdbuild Tools.vdsln /configuration Release
vdbuild Tools.vdsln /project Hello /optimize size /define TEST=1
```

On Windows, [`BuildProject.bat`](Building.md#the-project-of-an-application) does the same for applications that are built like those of TightOS.

## Templates

Each directory in `\Apps\VisualDev\Templates` is a kind of project in *New project*. It has a `Project.vdproj`, with three more names: `title`, `description` and
`order`, the place in the list. All other files of the directory are copied, and `$name$` in them becomes the name of the project. In the name of a file that is `_name_`.

## In the source

`Source\Apps\VisualDev`, in the [repository](Building.md#the-repositories) `TightOS-VisualDev`:

| Directory | What is in it |
|---|---|
| `Compiler` | `ProjectBuilder` builds a project, and `SolutionBuilder` several of them in the right order. It uses the library [BuildTools](../Libraries/BuildTools.md), which runs compilers and knows what has changed |
| `IDE` | `CodeServer` has the questions to `clangd` and their answers, and `CodeCompletion` decides when to ask it and what a choice does. The parameters are in `CodeParameters.cpp`, the errors in `CodeProblems.cpp`, the definitions in `CodeDefinition.cpp`, and the descriptions in `CodeHover.cpp`. Each dialog is a form with its own files, like `FindDialog.form`, and `IconForm` copies the icons to the project. `FormDesigner` displays a form, with `DesignSurface`, where the mouse works, `DesignControls`, which makes the controls, and `PropertyPane`. `MainForm`, in six files, `CodeEditor` (a [ScintillaEditor](../Controls/ScintillaEditor.md)), `OutputPane`, `ErrorList`, `DebugPane`, `ValueList`, `ValueTip` and `SolutionTree`. `Options` has what the user has chosen, and `OptionsForm` displays it |

Libraries of `TightOS-System` do the rest: [CodeTools](../Libraries/CodeTools.md) reads the `.vdsln` and `.vdproj` files and talks to `clangd`, [FormFiles](../Libraries/FormFiles.md) has the forms and `Resources.yaml`, and
[Debugger](../Libraries/Debugger.md) is the debugger.

To try a change without a new image, run `fileserv` on TightOS, which displays its address, and this on Windows:

```bat
BuildAndCopy.bat 192.168.1.50
```

It builds Visual Dev and copies what has changed. If the libraries there are not those that it was built with, Visual Dev could not start: it says so and
copies nothing. It keeps templates that are not the same there: `-y` after the address replaces them. A Visual Dev that is open stays the old one until it is started again. The address can also be in
`TIGHTOS_SERVER`, and the password of `fileserv` in `TIGHTOS_PASSWORD`.

Its settings and the list of recent solutions are in `\Apps\VisualDev`.
