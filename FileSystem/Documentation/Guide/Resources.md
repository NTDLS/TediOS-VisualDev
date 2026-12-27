# Resources

A project of [Visual Dev](VisualDev.md) can have pictures, strings and other files that are compiled into the application. The `.bxe` is then all that has to be copied.
The code has them by name:

```cpp
#include "Resources.h"

this->OpenButton.SetImage(Resources::Open.GetImage());
this->HelpBox.SetText(Resources::Help.Text());
this->SetText(Resources::Title);
```

*Project*, *Resources...* adds, changes and removes them. After *OK* the names are there while typing, and the next build compiles them.

| Kind | What it is in the code |
|---|---|
| Image, a PNG or BMP file | A [`Resource`](../Libraries/Imaging.md#resources). `GetImage()` is the `Image` for `SetImage()` and `DrawImage()`, `NULL` if the file is no picture |
| File, of any kind: a sound, a text, a database | A `Resource` too. `Data()` and `Size()` are its bytes, and `Text()` is the same with a 0 at the end |
| String | A `const char []`. It can have several lines |
| Icon | No name: it is [for Explore and the desktop](#the-icon-of-the-application) |

All of them share their names: an image and a string can not both be `Open`. A name has letters, digits and `_`, starts with a letter, and is no word of C++.

A [sound](../Libraries/Sound.md) that was compiled in:

```cpp
SoundEffect Ding;
Ding.LoadMemory(Resources::Ding.Data(), Resources::Ding.Size());
Ding.Play();
```

A string with values is a format:

```cpp
snprintf(sText, sizeof(sText), Resources::FilesFound, iFiles);
```

The compiler can not check such a format, because the string is in another file.

## The file

The resources are in `Resources.yaml`, a file of the project. It can also be edited as text:

```yaml
# The comments at the start stay. Visual Dev writes the rest again.
icon: [Icons/Hello_16.png, Icons/Hello_32.png]
images:
  Open: Icons/Open_16.png
files:
  Help: Help.txt
strings:
  Title: "Hello"
  Welcome: "Hello!\nThis is the second line."
```

- Paths are from the directory of `Resources.yaml`. The files stay where they are, except [icons](#the-icons-of-a-project), which are copied.
- Without the file, *Resources...* makes it in the directory `Source` of the project if there is one, and otherwise next to the project.
- Strings are compiled as they are. A form displays the characters of its font, which are not UTF-8, so other letters than those of English are not right.

A mistake in it, or a file that is not there, is an error of the build with its line.

Visual Dev and [`vdbuild`](VisualDev.md#vdbuild) make `Resources.h` and `Resources.cpp` next to it. Do not change them: they are written again when `Resources.yaml` has
changed. They do not have to be in the project, and `Resources.cpp` is compiled with it. It names the files with `#embed`, so a build also compiles it
again when a picture has changed. It is C++: in a project in C the files in C can not use the names, but the icon works.

## The icons of a project

A project has its own copy of each icon that it uses, in the directory `Icons` next to `Resources.yaml` and the forms. The build only reads those, so an application does not
need the icons of TediOS, neither to build it nor to run it. Another picture is only another file with that name.

Visual Dev makes the copies. Its dialog for an icon has those of the project first, with *(of the project)*, and then those of `System\Icons`. An icon of TediOS is copied to `Icons`
when you choose it. *Browse...* is for any other `.png` file: when it is not below the directory of `Resources.yaml` or the form, it is copied too. *Add image...* and *Add file...* only copy a file when it is an icon of
TediOS. Others stay where they are, like the pictures that several applications share.

## The icon of the application

`icon` has one or more PNG files, one for each size. *Add icon...* adds the one of 16 and the one of 32 pixels. Explore displays the one of 16 pixels, and the desktop the one of 32. If a size is not there, the next
larger one is made smaller, so one file of 32 or 64 pixels is enough. The title bar of the forms and the task bar have it too, for a form without [an icon of its own](Forms.md#the-icon-of-a-form). [Shortcuts](Desktop.md) to the application display it too, unless they name another one.

It is in the `.bxe`, but not in memory when the application runs. [`ApplicationIcon`](../Libraries/Imaging.md#the-icon-of-an-application) reads it. For a picture on a form, add it as an image too.

A project from *Application with forms* has an icon already: `Icons\Application_16.png` and `Icons\Application_32.png`. Put your own pictures in these files, or choose others.
