# TuxFiles

A file manager of its own, the same on every Linux: Debian, Ubuntu, Fedora, Arch and openSUSE, on KDE, GNOME or anything else. It only needs Qt 6.4 or newer.

*Um gerenciador de arquivos próprio, igual em todo Linux.*

## What it does

- **Computer**: the disks with how full they are, the network folders and your folders, all in one screen.
- **Tabs**, a path you can click or write, back, forward and up.
- **Icons or list**, with previews of pictures, and a panel with the details.
- **Type to filter** what is in the folder.
- **Copy and move in a line of tasks**, with pause and cancel. Nothing is written over without asking, and what is replaced goes to the trash.
- **Undo** for copying, moving, renaming, creating and sending to the trash.
- **Trash**, the same one the other programs use, with restore.
- Mouse, keyboard and touch.

- **Settings** on the side, with the window itself as the preview: colours, icons, opacity, blur, borders, corners, font, layout, behaviour, language and shortcuts, with undo.

## With TuxStyle

[TuxStyle](https://github.com/ramosbiro/tuxstyle) dresses the whole system: menu, bar, windows and icons. When it is in use, TuxFiles follows its mode, at once. TuxFiles does not need it: it brings the same drawings and has a look of its own. TuxStyle can also be installed from the settings of TuxFiles.

The drawings are only made in TuxStyle; `tools/icons.py` brings them here.

## Build

    cmake -S . -B build -G Ninja
    ninja -C build
    ./build/tests
    ./build/tuxfiles

## Licences

GPL-3.0-or-later. The line icons are from [Tabler](https://tabler.io/icons), under the MIT licence (`data/LICENSE-tabler`).
