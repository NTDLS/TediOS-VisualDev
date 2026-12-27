# Forms

A form of a [Visual Dev](VisualDev.md) project is a file, like `MainForm.form`. It says what is on the form, and Visual Dev makes the C++ from it. Your own class
only has what the form does.

Visual Dev displays it in the [designer](#the-designer), where you put controls on the form with the mouse. Shift+F7 displays the file itself:

```yaml
# The form MainForm.
Text: Hello
ClientSize: [300, 120]
AcceptButton: HelloButton
Controls:
  HelloLabel:
    Type: Label
    Text: Click the button.
    Location: [20, 20]
  HelloButton:
    Type: Button
    Text: "&Hello"
    Location: [20, 60]
    Size: [100, 28]
    Click: OnHello
```

| File | Whose it is |
|---|---|
| `MainForm.form` | Yours: the form and its controls |
| `MainForm.h`, `MainForm.cpp` | Yours: the class `MainForm`, which inherits from `MainFormDesign` |
| `MainFormDesign.h`, `MainFormDesign.cpp` | Made from `MainForm.form`: do not change them. They are written again when the form is saved, when the project is opened, and by a build |

The controls are members of `MainFormDesign`, so `MainForm` uses them by name:

```cpp
#include "MainFormDesign.h"

class MainForm : public MainFormDesign {
private:
	virtual void OnHello(Component *pSender) { this->HelloLabel.SetText("Hello!"); }
};
```

An event names a function. `MainFormDesign` has it as pure virtual, so the compiler says when `MainForm` does not have it. More than one event can have the same
function, and `pSender` is the control.

*Project*, *Add new form...* makes the three files of a new one, and *Application with forms* in *New project* starts with one. The names of the controls are there while typing
as soon as the form is saved.

## The designer

A `.form` file opens as the form, with the real controls on it. At the left is what can be put on it, at the right are the properties of what is selected. The text of the file
is still what counts: each change is written to it at once, Ctrl+Z takes it back, and Ctrl+S saves it. Shift+F7, or *Display as text* in the menu of the right mouse button, displays the text and
goes back. When the text has a mistake, it stays the text, and the status bar says what is wrong.

| To | Do this |
|---|---|
| Add a control | Click its type and draw it on the form, or click where it has to be. You can also drag the type to the form, or double-click it |
| Select | Click it. Ctrl or Shift and a click adds one, and a box around some selects them all |
| Move | Drag it, also into a `Panel` or out of it. The arrow keys move by a pixel, with Ctrl by 8 |
| Change the size | Drag the white squares. The form has them too. Shift and the arrow keys do the same |
| Write the function for an event | Double-click the control. For another event, choose it in *Events* |
| Go to the code | Double-click the form |

While you drag, edges jump to those of the other controls, with a line that displays which one, and else to the dots of the grid. Hold Alt to go anywhere. The status bar has the place and the size.

The menu of the right mouse button aligns the controls that are selected, gives them the same size or the same space between them, centers them, and brings them to the front or the back.
The one with the blue squares, which was selected last, is the one that the others follow. *Grid* turns the dots off.

| Key | What it does |
|---|---|
| Tab, Shift+Tab | Selects the next or previous control |
| Escape | Stops dragging, or selects the `Panel` or the form that the control is on |
| Enter | Goes to the properties |
| Delete, Ctrl+X, Ctrl+C, Ctrl+V, Ctrl+A | As always. What is copied is the text of the controls, so it can also be pasted in the text of a form. It goes into the `Panel` that is selected |
| Ctrl+D | The order of Tab: each control has its number. Click them one after the other in the order that you want. Escape ends it |

A `Timer` can not be seen on a form, so it is below it. A control of [your own](#your-own-controls) is a box with the name of its class.

### Its properties

What is gray is what the control has by itself, and is not in the file. Type another value, or use the button at the right of it, also with Alt+Down: it has a list of what is possible, a dialog for a color or
a text of several lines. An empty value, or *Default*, removes it from the file. *(Name)* is the name of the member. When you change it, the code of `MainForm` still has the old one.

With more than one control selected, only what all of them have is there, and a change is for all.

### Functions for events

A double click on a button adds `Click: OnOkButton` to the form, the function to the class in `MainForm.h` and to `MainForm.cpp`, and goes there. When it is there already, it only goes there.
The function has the name of the control and of the event, like `OnNameBoxTextChanged`. A double click is for the event that is used most: `Click` for a button, `CheckedChanged` for a check box, `Tick` for a `Timer`.

*Events* has all of them. The button of an event makes a new function too, or lets you choose one that another control uses. To remove an event, choose *None*, and delete the function yourself.

## Properties

A property has the name of its function: `ReadOnly: true` is `SetReadOnly(true)`. What is not in the file is as the control has it by itself. The pages of
the [controls](../Controls/README.md) say what each one does.

| Value | How it is written |
|---|---|
| A text | `Text: Hello`. In `" "` when it has a `#` or `: `, or starts with a sign like `&`, and `\n` is a new line there |
| Yes or no | `true` or `false` |
| A place or a size | `[20, 60]`, in pixels |
| A color | `0xE0E0E0`, or one of the [theme](../API/Theme.md) like `COLOR_CONTENT`. Not `#E0E0E0`: that is a comment |
| More than one | `Items: [One, "Two, and more"]` |
| An image | The name of an image in the [resources](Resources.md): `Image: Open` |
| `Anchor` | `[Left, Right]`: any of `Left`, `Top`, `Right` and `Bottom` |

The form itself has `BorderStyle` (`None`, `Fixed`, `Sizable`), `Text`, `ClientSize`, `MinimumSize`, `CanMinimize`, `CanMaximize`, `CanClose`, `CanActivate`, `ShowInTaskbar`, `Layer` (`Normal`, `Bottom`, `Topmost`), `BackColor`, `ForeColor`, `AllowDrop`, `AllowDropFiles`, `AcceptButton`, `CancelButton`, and the events `Closed`, `Activated` and `Deactivated`. `AcceptButton` and `CancelButton` are the name of a button.

All controls have `Text`, `Location`, `Size`, `Anchor`, `BackColor`, `ForeColor`, `Enabled`, `Visible`, `TabStop`, `AllowDrop`, `AllowDropFiles`, and the events `Click`, `DoubleClick`, `TextChanged`, `Resize`, `GotFocus`, `LostFocus`, `ItemDrag`, `DragOver`, `DragLeave`, `DragDrop`. These have more:

| Type | Properties | Events |
|---|---|---|
| [`Button`](../Controls/Button.md) | `Image`, `DialogResult` (`None`, `Ok`, `Cancel`, `Yes`, `No`) | - |
| [`CheckBox`](../Controls/CheckBox.md) | `AutoSize`, `Checked` | `CheckedChanged` |
| [`ColorPicker`](../Controls/ColorPicker.md) | `Color` | `ColorChanged` |
| [`ComboBox`](../Controls/ComboBox.md) | `Items`, `SelectedIndex` | `SelectedIndexChanged` |
| [`ConsoleView`](../Controls/ConsoleView.md) | - | `Ended` |
| [`DataGrid`](../Controls/DataGrid.md) | - | `SelectedCellChanged`, `CellActivated`, `SortClicked` |
| [`ImageBox`](../Controls/ImageBox.md) | `Image`, `Panning` | `ZoomChanged` |
| [`Label`](../Controls/Label.md) | `AutoSize`, `TextAlign` (`Left`, `Center`, `Right`) | - |
| [`LineChart`](../Controls/LineChart.md) | `ValueText` | - |
| [`ListBox`](../Controls/ListBox.md) | `Border`, `AlignUnits`, `MultiSelect`, `Items`, `SelectedIndex` | `SelectedIndexChanged`, `ItemActivated` |
| [`ListView`](../Controls/ListView.md) | `CheckBoxes`, `MultiSelect` | `SelectedRowChanged`, `RowActivated`, `RowCheckChanged`, `SortClicked`, `ColumnResized` |
| [`Panel`](../Controls/Panel.md) | `BorderStyle` (`None`, `Line`, `Group`) | - |
| [`Picture`](../Controls/Picture.md) | `SizeMode` (`Normal`, `Center`, `Stretch`, `Zoom`, `AutoSize`), `Border`, `Image` | - |
| [`ProgressBar`](../Controls/ProgressBar.md) | `Range`, `Value`, `ShowText` | - |
| [`RadioButton`](../Controls/RadioButton.md) | `AutoSize`, `Checked` | `CheckedChanged` |
| [`ScrollBar`](../Controls/ScrollBar.md) | `Vertical`, `Range`, `SmallChange`, `Value` | `Scroll` |
| [`Slider`](../Controls/Slider.md) | `Range`, `Steps`, `Value` | `Changed`, `Chosen` |
| [`Splitter`](../Controls/Splitter.md) | `Vertical`, `Limits` | `Moved` |
| [`TabStrip`](../Controls/TabStrip.md) | `CloseButtons`, `Items`, `SelectedIndex` | `SelectedIndexChanged`, `CloseClicked` |
| [`TextBox`](../Controls/TextBox.md) | `MaxLength`, `PasswordChar`, `ReadOnly` | - |
| [`TextEditor`](../Controls/TextEditor.md) | `LineNumbers`, `ReadOnly` | `CursorMoved`, `Changed` |
| [`Timer`](../Controls/Timer.md) | `Interval`, `Enabled` | `Tick` |
| [`TreeList`](../Controls/TreeList.md) | - | `SelectedRowChanged`, `RowActivated`, `RowToggled`, `CellEdited` |
| [`TreeView`](../Controls/TreeView.md) | `MultiSelect` | `AfterSelect`, `BeforeExpand`, `NodeActivated` |

- `Controls` of a `Panel` are on it, with places that count from its corner. They are members of the form too, so all names on a form are different.
- Of the `RadioButton`s on the same parent one is checked, so each group needs a `Panel`.
- The order of the controls is the order of Tab, which Ctrl+D changes in the designer. The last one is on top of the others.
- A `Timer` has no place. `Enabled: true` starts it.
- `Vertical` of a `ScrollBar` and a `Splitter` is for its constructor.
- Menus, toolbars, a status bar and the columns of a list are not in the file yet: add them in the constructor of `MainForm`, which runs after the controls are there.

## Your own controls

A class that inherits from [`Control`](../Controls/Control.md) needs its header. It has what all controls have, and the rest is for the code of `MainForm`:

```yaml
Controls:
  Face:
    Type: ClockFace
    Include: ClockFace.h
    Location: [20, 20]
    Size: [90, 90]
```

## Mistakes

A property that does not exist, a wrong value or a name that is there twice is an error of the build, with its line. The names of the controls and functions must be names in
C++, and other ones than those that a form has already, like `Text` or `OnPaint`.

Your comments stay when the designer writes the file. What was in `{ }` in one line gets a line for each property then.
