# TuxFiles

A file manager of its own, the same on every Linux: Debian, Ubuntu, Fedora, Arch and openSUSE, on KDE, GNOME or anything else. It only needs Qt 6.4 or newer.

*Um gerenciador de arquivos próprio, igual em todo Linux.*

## What it does

- **Computer**: the disks, the partitions of each one with how full they are, the network folders and your folders. An administrator opens them without the password.
- **Tabs**, a path you can click or write, back, forward and up.
- **Icons or list**, with previews of pictures, and a panel with the details.
- **Type to filter** what is in the folder.
- **Copy and move in a line of tasks**, with pause and cancel. Nothing is written over without asking, and what is replaced goes to the trash.
- **Drag and drop**, between folders, tabs, sides and other programs. It asks whether to move or to copy; Shift moves and Ctrl copies.
- **Preview** with the space bar: pictures, text, PDF, video and sound.
- **Split view** with F3, two folders side by side.
- **Search** in the folders inside, by name and inside the files.
- **Open with** any program, once or always.
- **Folders of other computers**, by SMB and SFTP. A refused password is never tried again by itself, and no password is kept.
- **Undo** for copying, moving, renaming, creating and sending to the trash.
- **Trash**, the same one the other programs use, with restore.
- Mouse, keyboard and touch.
- **18 languages**, following the system or chosen in the settings.

- **Settings** on the side, with the window itself as the preview: colours, icons, opacity, blur, borders, corners, font, layout, behaviour, language and shortcuts, with undo.

## With TuxStyle

[TuxStyle](https://github.com/ramosbiro/tuxstyle) dresses the whole system: menu, bar, windows and icons. When it is in use, TuxFiles follows its mode, at once. TuxFiles does not need it: it brings the same drawings and has a look of its own. TuxStyle can also be installed from the settings of TuxFiles.

The drawings are only made in TuxStyle; `tools/icons.py` brings them here.

## Better with

Nothing here is required; each one adds a part:

- `poppler-utils`: the pages of a PDF in the preview.
- The multimedia module of Qt for QML: video and sound in the preview.
- `gvfs` (with its SMB part) or `kio-fuse`: folders of other computers. `smbclient` checks the password first and tells what is wrong.

## Install

Everything is in the [releases](https://github.com/ramosbiro/tuxfiles/releases/latest).

**Fedora, Bazzite, Aurora** and what comes from Fedora 45: in your own folder, without the password. This copy updates itself.

    tar -xzf tuxfiles-*-fedora45.x86_64.tar.gz -C ~/.local

There is also an `.rpm`.

**Debian 12 and 13, Ubuntu 24.04:**

    sudo apt install ./tuxfiles-*-debian12.x86_64.deb

On the other systems, build it from the source.

## Build

    cmake -S . -B build -G Ninja
    ninja -C build
    ./build/tests
    ./build/tuxfiles

## How it is made

The [latest version](https://github.com/ramosbiro/tuxfiles/releases) is in the releases.

- **Stack:** C++20 and Qt 6 (QML), Linux system calls for the files, UDisks2 for the disks, GVfs or KIO FUSE for other computers.
- **Central idea:** a core library apart from the interface. Copies are made under a temporary name and renamed at the end, and the original goes only when the new one is on the disk.
- **Tests:** 19 test functions with real files, in a folder made for them.

The decisions, numbers and limits are in [TECHNOLOGY.md](TECHNOLOGY.md) (*em português: [TECNOLOGIA.md](TECNOLOGIA.md)*).

## Support
This project is made by one person, in free time, and it is free, with no ads and no accounts. If it was useful to you, your support, of any amount, helps the work to go on. **[Support](https://ramosbiro.github.io/apoio/?lang=en)** (Pix, for Brazilian banks). A star or a report also helps.

## Licences

GPL-3.0-or-later. The line icons are from [Tabler](https://tabler.io/icons), under the MIT licence (`data/LICENSE-tabler`).
