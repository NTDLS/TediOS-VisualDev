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
| `MainFormDesign.h`, `MainFormDesign.cpp` | Made from `MainForm.form`: do not change them. In the project pane they are below the form. They are written again when the form is saved, when the project is opened, and by a build |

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
| Make a menu, or the buttons of a tool bar | See [Menus, tool bars and columns](#menus-tool-bars-and-columns) |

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

A `Timer` and a `ContextMenu` can not be seen on a form, so they are below it. A control of [your own](#your-own-controls) is a box with the name of its class.

### Menus, tool bars and columns

The items of a menu, the buttons of a `ToolBar`, the panels of a `StatusBar` and the columns of a `ListView` or a `TreeList` are edited where they are:

- **A menu**: put a `MainMenu` on the form, or a `ContextMenu`, and type. Enter goes on to the next *Type here*, and `-` makes a line between items. Click an item to select it: its menu
  stays open, and the place at its right is for a menu of its own.
- **A tool bar**: the `+` displays the icons to choose from. The project gets [its own copy](Resources.md#the-icons-of-a-project) of the one that you choose, and *Browse...* is for a file of your own.
- **A status bar**: the `+` adds a panel. Type its text, and drag its left edge for the width.
- **Columns**: select the list first. The `+` adds a column, and the right edge of a column is for its width. A width of 0 is the room that the others leave.

Each one is a member of the form, like a control, and gets its name from its text: *Save &as...* is `SaveAsItem`. Its properties are at the right, and a double click writes the function for its `Click`.

| Key | What it does with the one that is selected |
|---|---|
| Letters, F2 | Its text: a new one, or the one that it has. For a button, F2 is for the icon |
| The arrow keys | The one next to it. At the end, a new one. Right or Down goes into a menu, Left or Up out of it |
| Ctrl and the arrow keys | Moves it. You can also drag it, to another menu too: over the name of a menu it goes to the end of that one |
| Insert | A new one before it |
| Delete, Ctrl+X, Ctrl+C, Ctrl+V | As always. What is pasted comes after it |
| Escape | Selects the menu, the bar or the list that it is in |

To display a `ContextMenu` on a right click, choose it as the `ContextMenu` of the form or of a control.

### Its properties

What is gray is what the control has by itself, and is not in the file. Type another value, or use the button at the right of it, also with Alt+Down: it has a list of what is possible, a dialog for a color, an icon, a shortcut or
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
| An icon | A `.png` file, from the directory of the form: `Icon: Icons/Save_16.png`. It is compiled into the application, and a file that is not there is an error of the build. Only one of `Icon` and `Image` |
| A shortcut | `Ctrl+S`, `Ctrl+Shift+F5`, `F2`: any of `Ctrl`, `Alt` and `Shift`, and a letter, a digit, `F1` to `F12`, or a key like `Enter`, `Delete` or `Left`. A key without `Ctrl` or `Alt`, like `H` in a game, does not get to the controls of the form any more |
| `Anchor` | `[Left, Right]`: any of `Left`, `Top`, `Right` and `Bottom` |

The form itself has `BorderStyle` (`None`, `Fixed`, `Sizable`), `Text`, `ClientSize`, `MinimumSize`, [`Icon`, `Image`, `ShowIcon`](#the-icon-of-a-form), `CanMinimize`, `CanMaximize`, `CanClose`, `CanActivate`, `ShowInTaskbar`, `Layer` (`Normal`, `Bottom`, `Topmost`), `BackColor`, `ForeColor`, `AllowDrop`, `AllowDropFiles`, `AcceptButton`, `CancelButton`, `ContextMenu`, and the events `Closed`, `Activated`, `Deactivated`, `FilesDropped`, and `TrayClick`, `TrayDoubleClick` and `TrayMenu` of the [icon beside the clock](../Forms/Form.md), which the code puts there with `SetTrayIcon()`. `AcceptButton` and `CancelButton` are the name of a button, `ContextMenu` is that of a [`ContextMenu`](#menus-and-bars).

All controls have `Text`, `Location`, `Size`, `Anchor`, `BackColor`, `ForeColor`, `Enabled`, `Visible`, `TabStop`, `AllowDrop`, `AllowDropFiles`, `ContextMenu`, and the events `Click`, `DoubleClick`, `TextChanged`, `Resize`, `GotFocus`, `LostFocus`, `ItemDrag`, `DragOver`, `DragLeave`, `DragDrop`. These have more:

| Type | Properties | Events |
|---|---|---|
| [`AnimationView`](../Controls/AnimationView.md) | `Image` or `Icon` (all frames), `FrameWidth`, `Interval`, `Running` | - |
| [`Button`](../Controls/Button.md) | `Icon`, `Image`, `DialogResult` (`None`, `Ok`, `Cancel`, `Yes`, `No`) | - |
| [`CheckBox`](../Controls/CheckBox.md) | `AutoSize`, `Checked` | `CheckedChanged` |
| [`ColorPicker`](../Controls/ColorPicker.md) | `Color` | `ColorChanged` |
| [`ComboBox`](../Controls/ComboBox.md) | `Items`, `SelectedIndex` | `SelectedIndexChanged` |
| [`ConsoleView`](../Controls/ConsoleView.md) | - | `Ended` |
| [`ContextMenu`](../Controls/Menu.md) | [`Items`](#menus-and-bars) | `Opening` |
| [`DataGrid`](../Controls/DataGrid.md) | - | `SelectedCellChanged`, `CellActivated`, `SortClicked` |
| [`ImageBox`](../Controls/ImageBox.md) | `Image`, `Panning` | `ZoomChanged` |
| [`Label`](../Controls/Label.md) | `AutoSize`, `TextAlign` (`Left`, `Center`, `Right`) | - |
| [`LineChart`](../Controls/LineChart.md) | `ValueText` | - |
| [`ListBox`](../Controls/ListBox.md) | `Border`, `AlignUnits`, `MultiSelect`, `Items`, `SelectedIndex` | `SelectedIndexChanged`, `ItemActivated` |
| [`ListView`](../Controls/ListView.md) | `CheckBoxes`, `MultiSelect`, `ScrollAcross`, `ColumnReorder`, `GridLines`, `FullRowSelect`, [`Columns`](#columns) | `SelectedRowChanged`, `RowActivated`, `RowCheckChanged`, `SortClicked`, `ColumnResized`, `ColumnMoved` |
| [`MainMenu`](../Controls/Menu.md) | [`Items`](#menus-and-bars) | - |
| [`Panel`](../Controls/Panel.md) | `BorderStyle` (`None`, `Line`, `Group`) | - |
| [`Picture`](../Controls/Picture.md) | `SizeMode` (`Normal`, `Center`, `Stretch`, `Zoom`, `AutoSize`), `Border`, `Image` | - |
| [`ProgressBar`](../Controls/ProgressBar.md) | `Range`, `Value`, `ShowText` | - |
| [`RadioButton`](../Controls/RadioButton.md) | `AutoSize`, `Checked` | `CheckedChanged` |
| [`ScrollBar`](../Controls/ScrollBar.md) | `Vertical`, `Range`, `SmallChange`, `Value` | `Scroll` |
| [`Slider`](../Controls/Slider.md) | `Range`, `Steps`, `Value` | `Changed`, `Chosen` |
| [`Splitter`](../Controls/Splitter.md) | `Vertical`, `Limits` | `Moved` |
| [`StatusBar`](../Controls/StatusBar.md) | [`Panels`](#menus-and-bars) | - |
| [`TabStrip`](../Controls/TabStrip.md) | `CloseButtons`, `Items`, `SelectedIndex` | `SelectedIndexChanged`, `CloseClicked` |
| [`TextBox`](../Controls/TextBox.md) | `MaxLength`, `PasswordChar`, `Placeholder`, `ReadOnly` | - |
| [`TextEditor`](../Controls/TextEditor.md) | `LineNumbers`, `ReadOnly` | `CursorMoved`, `Changed` |
| [`Timer`](../Controls/Timer.md) | `Interval`, `Enabled` | `Tick` |
| [`ToolBar`](../Controls/ToolBar.md) | [`Buttons`](#menus-and-bars) | `HintChanged` |
| [`ToolButton`](../Controls/ToolButton.md) | `Image` or `Icon`, `DisabledImage` or `DisabledIcon`, `FaceSize` | - |
| [`TreeList`](../Controls/TreeList.md) | [`Columns`](#columns) | `SelectedRowChanged`, `RowActivated`, `RowToggled`, `CellEdited`, `ButtonClicked` |
| [`TreeView`](../Controls/TreeView.md) | `MultiSelect`, `ShowLines` | `AfterSelect`, `BeforeExpand`, `NodeActivated` |

- `Controls` of a `Panel` are on it, with places that count from its corner. They are members of the form too, so all names on a form are different.
- Of the `RadioButton`s on the same parent one is checked, so each group needs a `Panel`.
- The order of the controls is the order of Tab, which Ctrl+D changes in the designer. The last one is on top of the others.
- A `Timer` has no place. `Enabled: true` starts it.
- `Vertical` of a `ScrollBar` and a `Splitter` is for its constructor.
- The columns of a `DataGrid` come from its data, so they are not in the file.

## Menus and bars

```yaml
ContextMenu: FormMenu
Controls:
  Menu:
    Type: MainMenu
    Items:
      FileMenu:
        Text: "&File"
        Items:
          OpenItem:
            Text: "&Open..."
            Icon: Icons/Folder_16.png
            Shortcut: Ctrl+O
            Click: OnOpen
          RecentItem:
            Text: "&Recent"
            Items:
              ClearItem: {Text: Clear the list, Click: OnClear}
          Separator1:
            Type: Separator
          ExitItem: {Text: "E&xit", Click: OnExit}
  Tools:
    Type: ToolBar
    HintChanged: OnHint
    Buttons:
      OpenButton: {Icon: Icons/Folder_16.png, Hint: Open a file, Click: OnOpen}
  Status:
    Type: StatusBar
    Text: Ready
    Panels:
      LinePanel: {Text: Line 1, Width: 90}
  FormMenu:
    Type: ContextMenu
    Items:
      AboutItem: {Text: "&About", Click: OnAbout}
```

| In | Is | Its properties | Events | In the class |
|---|---|---|---|---|
| `Items` of a `MainMenu` | A menu, at most 12 | `Text`, `Items` | `Opening` | `ContextMenu *FileMenu` |
| `Items` of a menu | An item | `Text`, `Shortcut`, `Icon`, `Image`, `Checked`, `Enabled`, `Items` for a menu of its own | `Click` | `MenuItem *OpenItem` |
| `Buttons` | A button | `Icon`, `Image`, `Hint`, `Text`, `DropDown`, `Enabled`, `Visible` | `Click` | `ToolBarButton *OpenButton` |
| `Panels` | A panel, at most 6 | `Text`, `Width` (100) | - | `int LinePanel` |

`Type: Separator` is a line between items or buttons. The others need no `Type`. The code uses them by name:

```cpp
void MainForm::OnOpen(Component *pSender)
{
	this->ExitItem->SetEnabled(false);
	this->Status.SetPanelText(this->LinePanel, "Line 2");
	this->RecentItem->AddSubMenu()->Add("Notes.txt", this, &MainForm::OnRecent);		//Into the menu that it has.
}
```

- A form has at most one `MainMenu` and one `StatusBar`. They are on the form itself, and have no `Location` and no `Size`.
- A `ToolBar` without `Location` and `Size` is below the menu, as wide as the form, and a second one is below the first. On a `Panel` it is at the top of that. With them, it is where you want it.
- `[0, 0]` of the form is the corner above the menu, so the first control needs a place below the bars. A menu is 22 pixels high, and a tool bar 28.

## The icon of a form

```yaml
Text: Hello
Icon: Icons/Hello_16.png
```

It is at the left of the title bar, and in the task bar and the list of Alt+Tab. In the designer, click the form and choose `Icon`. `Image` is the same with a picture of the [resources](Resources.md), for one that the code uses too.

A form without one has [that of the application](Resources.md#the-icon-of-the-application). A dialog, with `ShowInTaskbar: false`, has none then. `ShowIcon: false` leaves the title bar without an icon, but not the task bar.
Both have 16 x 16 pixels, and a larger picture is made smaller.

The code can change it while the application runs, with [`SetIcon()`](../Forms/Form.md).

## Columns

```yaml
  Files:
    Type: ListView
    Location: [8, 60]
    Size: [400, 200]
    Columns:
      NameColumn: {Text: Name}
      SizeColumn: {Text: Size, Width: 80, Right: true, Units: true}
```

| Type | Properties of a column | At most |
|---|---|---|
| `ListView` | `Text`, `Width`, `Right`: the text is at the right, `Units`: for texts like `12 KB`, see `SetColumnUnits()` | 10 |
| `TreeList` | `Text`, `Width`, `Editable`: the user can type in it | 6 |

A column without `Width` gets the room that the others leave. The members are numbers, so the code does not have to count: `this->Files.SetCell(0, this->SizeColumn, "12 KB")`.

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

## A form that others inherit from

`Type` and `Include` of the form itself are the class that it inherits from, instead of `Form`:

```yaml
Type: DialogForm
Include: DialogForm.h
Text: Find
```

`DialogForm` inherits from `Form`, and needs a constructor without arguments. What it has on it is there in the application, but the designer does not display it.

## Mistakes

A property that does not exist, a wrong value or a name that is there twice is an error of the build, with its line. The names of the controls and functions must be names in
C++, and other ones than those that a form has already, like `Text` or `OnPaint`.

Your comments stay when the designer writes the file. What was in `{ }` in one line gets a line for each property then.
