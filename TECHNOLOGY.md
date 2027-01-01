# TuxFiles: technology

[Em português](TECNOLOGIA.md) · [README](README.md)

> This document describes version 0.5.0, published in the [releases](https://github.com/ramosbiro/tuxfiles/releases).

TuxFiles is a file manager that looks and works the same on every Linux desktop. The hard part is not showing folders: it is moving and replacing the files of a person without ever losing one, whether the disk is full, a cable is pulled out or the task is cancelled halfway, while the window stays responsive.

## Stack

| Layer | Technology | Why |
|---|---|---|
| Core | C++20 and Qt 6.4 or newer | Direct access to Linux system calls, and a Qt version chosen as the minimum so that it does not need the newest system. |
| Interface | QML with Qt Quick, "Basic" style | The program draws itself, so it is the same on KDE, GNOME or any other desktop. |
| File operations | Linux system calls (`renameat2`, `FICLONE`, `copy_file_range`, `syncfs`) | Control over each step and over each error. |
| Disks | UDisks2, by D-Bus | Mounts and ejects without the program running as root. |
| Folders of other computers | GVfs (`gio`) or KIO FUSE, with `smbclient` to check first | Uses what the desktop already has. |
| Icons | SVG painted by JavaScript in `QJSEngine` | The same painting code of TuxStyle, without rewriting it in C++. |
| Build and tests | CMake, Ninja and Qt Test | The usual tools of a Qt project. |

## Architecture

```mermaid
flowchart TD
  qml["QML interface"] --> app["App: clipboard, preview, settings"]
  qml --> folder["Folder: list and search"]
  qml --> work["Work: line of tasks"]
  qml --> places["Places: disks"]
  qml --> server["Server: SMB and SFTP"]
  qml --> look["Style: look and icons"]
  work --> trash["Trash: freedesktop.org format"]
  folder --> trash
  work --> kernel["Linux system calls"]
  places --> udisks["UDisks2"]
  server --> gvfs["GVfs or KIO FUSE"]
  look --> tuxstyle["TuxStyle mode, if in use"]
```

The core is a library apart from the interface, in [CMakeLists.txt](CMakeLists.txt), and the tests use it without opening a window. Each C++ class has one subject and is offered to QML by properties and signals.

The slow work stays out of the thread of the interface. Copies run in a thread of their own, folders are read in a pool, and disks are measured one by one, so a server that does not answer does not hold the others.

## Engineering decisions

1. **Half a file never has the final name.** A copy that is interrupted could leave a broken file that looks whole. [work.cpp](src/work.cpp) copies to a temporary name next to the destination and renames only at the end. If the task is cancelled or fails, the temporary one is erased.
2. **The original goes only when the new one is on the disk.** Moving to another disk is a copy followed by a deletion, and the system may still hold the copy in memory. Before erasing, the program calls `syncfs` on the destination. If anything could not be read or copied, the original stays.
3. **Never over something by accident.** Between checking that a name is free and using it, another program may take it. The rename uses `renameat2` with `RENAME_NOREPLACE`, which does both in one step, with a fallback for disks that do not support it. When the person chooses to replace, the old file goes to the trash, and only after the new one is whole.
4. **The fastest copy that each disk allows.** The program first asks for a clone, which on Btrfs and XFS is immediate and takes no extra space. Then it tries `copy_file_range`, inside the kernel, and at last ordinary reading and writing. The person does not have to choose anything.
5. **A list that does not jump.** Reloading a whole folder at each change loses the scrolling and the selection. [folder.cpp](src/folder.cpp) compares what was shown with what there is now, and inserts, moves or removes only the rows that changed. When there are 200 changes or more, it starts the list again, which is cheaper.
6. **One painter for two programs.** The icons are drawn only in [TuxStyle](https://github.com/ramosbiro/tuxstyle), and [tools/icons.py](tools/icons.py) brings the drawings and the JavaScript that colors them. [style.cpp](src/style.cpp) runs that code in the engine of Qt, completing the functions that older versions lack. A mode of TuxStyle gives the same result in both.
7. **Optional parts found while running.** Blur behind the window exists only on KDE. [haze.cpp](src/haze.cpp) looks for the library of KDE when the program opens, instead of requiring it in the build. The same program opens on GNOME, without a missing dependency.

## Numbers

Counted in this repository, version 0.4.0.

| What | Count |
|---|---|
| C++ in `src/` | 3,760 lines in 21 files |
| QML | 1,985 lines in 22 files |
| Test functions | 19 (one of them only runs with a real server) |
| Combinations tested when a name already exists | 8 (copy and move, with four answers) |
| Drawings of icons / names they serve | 174 / 1,008 |
| Languages / texts in each one | 18 / 333 |

## Quality and releases

- [The tests](tests/tests.cpp) work with real files, in a temporary folder with a trash of its own. They cover copying, moving, undoing, conflicts, the trash, search, cancelling halfway and moving to another disk.
- They also check that deleting does not follow links, that a folder is not moved into itself and that a file that cannot be read is not removed from where it was.
- The code is compiled with `-Wall -Wextra`.
- GitHub Actions builds it on Fedora 45 and on Debian 12, runs the tests on both and, for each tag, publishes the packages with their SHA-256 sums.
- **Updates:** the copy in the home folder updates itself. It asks GitHub once an hour while the window is open, checks the SHA-256 and asks the new program for its version on this system before it takes the place of the old one. The next window is already the new one. A package of the system needs the password, so there it is a button. A program built from the source only tells.

## Privacy and security

- There is no account, telemetry or usage data in the code.
- **What goes to the network:** the check for a new version, that can be turned off in the settings, and what the person asks for: the connection to a folder of another computer and the installation of TuxStyle.
- TuxStyle is taken from its latest release and installed only if the SHA-256 matches.
- **Passwords of servers:** they are not written in the settings. A password that was refused is not tried again by itself, so that it does not lock an account. The addresses of the servers are kept.
- **Permissions:** the program runs as the ordinary user. To mount a disk, UDisks2 decides whether the password of the system is needed.
- Programs are started with a list of arguments, without a shell, so a strange file name is only a name.
- The settings of TuxStyle, which other programs can write, are checked before use.

## Known limits

- The ready packages are for Fedora 45 and the systems made from it, and for Debian 12 and 13 and Ubuntu 24.04. On the others it has to be compiled.
- A partition that only root reads was tried with ext4 and FAT. The kernel does not offer this for every file system.
- In Arabic the texts are translated, but the window is not mirrored.
- Undo lasts while the program is open, and keeps the last 50 actions.
- A copy keeps permissions, dates, links and the extended attributes of the user, but not the owner or access control lists.
- Special files, such as pipes and devices, are not copied.
- Search goes through the folders each time, without an index, and stops at 5,000 results. The search inside files covers only text, up to 8 MiB for each file.
- Folders of other computers need GVfs or KIO FUSE installed. PDF, video and sound in the preview need the optional parts listed in the [README](README.md#better-with).

## License and credits

- TuxFiles: [GPL-3.0-or-later](LICENSE).
- Line icons: [Tabler Icons](https://tabler.io/icons), MIT ([license](data/LICENSE-tabler)).
- Icon drawings and their painter: [TuxStyle](https://github.com/ramosbiro/tuxstyle), GPL-3.0-or-later, by the same author.
- Used from the system, not distributed here: Qt 6, UDisks2, GVfs, KIO FUSE, `smbclient` and `poppler-utils`.
