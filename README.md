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

It takes the colours and the icons of your system.

## Build

    cmake -S . -B build -G Ninja
    ninja -C build
    ./build/tests
    ./build/tuxfiles

## Licences

GPL-3.0-or-later. The line icons are from [Tabler](https://tabler.io/icons), under the MIT licence (`data/LICENSE-tabler`).
