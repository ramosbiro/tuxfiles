# Changelog

## 0.5.0 (2027-01-01)

- It updates itself when it is in the home folder. The new version is checked before it takes the place of the old one, and the next window is already the new one. It can be turned off in the settings, under About.
- A package for Debian 12 and 13 and Ubuntu 24.04.
- The partitions that only root reads also open on Debian 12.
- The cards were black with the Qt of Debian 12 and Ubuntu 24.04.
- The window is never larger than the screen.
- `tuxfiles --version` answers without a screen, and without one the program says so instead of falling.

On Fedora, Bazzite and Aurora: `tar -xzf tuxfiles-0.5.0-fedora45.x86_64.tar.gz -C ~/.local`
On Debian and Ubuntu: `sudo apt install ./tuxfiles-0.5.0-debian12.x86_64.deb`

## 0.4.0 (2026-12-31)

The first version to download. It is a beta: try it with files that have a copy somewhere else.

- Computer page with the disks, their partitions and how full they are, the network folders and your folders.
- Tabs, split view, preview, search, copy and move with undo, and the trash of the system.
- A partition of the system asks for the password in the window of the system, and stays open until the window closes.
- 18 languages, and the look of TuxStyle when it is there.
- Built for Fedora 45 and what comes from it, as Bazzite and Aurora. For the other systems, build it from the source.

Install in your own folder, without the password: `tar -xzf tuxfiles-0.4.0-fedora45.x86_64.tar.gz -C ~/.local`
