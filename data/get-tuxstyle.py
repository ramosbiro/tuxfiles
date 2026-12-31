"""Installs the latest release of TuxStyle for whoever asked, from TuxFiles. It says how it goes in lines: step, part, problem.

With what it needs already in the system, it goes to the home folder, without any password, and then keeps itself up to date.
Otherwise it is the package of the release, that brings the rest with it: the system asks for the password."""
import hashlib
import io
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request

FROM = "https://github.com/ramosbiro/tuxstyle/releases/latest/download/"
LARGEST = 40 << 20
NAMES = {"home": r"tuxstyle-[0-9.]+\.tar\.gz", "deb": r"tuxstyle_[0-9.]+_all\.deb", "rpm": r"tuxstyle-[0-9.]+-1\.noarch\.rpm"}
ID = "io.github.ramosbiro.TuxStyle"


def stop(why):
    print("problem", why, flush=True)
    sys.exit(1)


def get(name, most, told=False):
    with urllib.request.urlopen(urllib.request.Request(FROM + name, headers={"User-Agent": "tuxfiles"}), timeout=30) as page:
        whole, content = int(page.headers.get("Content-Length") or 0), b""
        while piece := page.read(1 << 15):
            content += piece
            if len(content) > most:
                raise ValueError("too large")
            if told and whole:
                print(f"part {len(content) / whole:.2f}", flush=True)
    return content


def able():
    """Whether everything TuxStyle needs is here."""
    test = "import gi\ngi.require_version('Gtk', '3.0')\ntry: gi.require_version('WebKit2', '4.1')\nexcept ValueError: gi.require_version('WebKit2', '4.0')\nfrom gi.repository import Gtk, WebKit2"
    return sys.version_info >= (3, 10) and subprocess.run(["/usr/bin/python3", "-c", test], capture_output=True).returncode == 0


def at_home(content):
    home = os.path.expanduser("~/.local")
    share = os.path.join(home, "share")
    with tempfile.TemporaryDirectory(prefix="tuxstyle-") as folder:
        with tarfile.open(fileobj=io.BytesIO(content), mode="r:gz") as archive:
            for member in archive:
                path = os.path.normpath(member.name).split(os.sep)
                if not member.isfile() or len(path) < 3 or ".." in path or path[1] not in ("tuxstyle", "data"):
                    continue
                place = os.path.join(folder, *path[1:])
                os.makedirs(os.path.dirname(place), exist_ok=True)
                with open(place, "wb") as file:
                    shutil.copyfileobj(archive.extractfile(member), file)
        if not os.path.exists(os.path.join(folder, "tuxstyle", "app.py")):
            raise ValueError("not the program")
        last = os.path.join(share, "tuxstyle", "tuxstyle")
        os.makedirs(os.path.dirname(last), exist_ok=True)
        shutil.rmtree(last + ".new", ignore_errors=True)
        shutil.copytree(os.path.join(folder, "tuxstyle"), last + ".new")
        shutil.rmtree(last, ignore_errors=True)
        os.replace(last + ".new", last)

        def put(name, place, change=lambda text: text, mode=0o644):
            os.makedirs(os.path.dirname(place), exist_ok=True)
            with open(os.path.join(folder, "data", name), encoding="utf-8") as file:
                text = change(file.read())
            with open(place, "w", encoding="utf-8") as file:
                file.write(text)
            os.chmod(place, mode)
        program = os.path.join(home, "bin", "tuxstyle")
        put(ID + ".svg", f"{share}/icons/hicolor/scalable/apps/{ID}.svg")
        put(ID + ".metainfo.xml", f"{share}/metainfo/{ID}.metainfo.xml")
        put(ID + ".desktop", f"{share}/applications/{ID}.desktop", lambda text: re.sub("^Exec=tuxstyle", "Exec=" + program, text, flags=re.M))
        put("tuxstyle.in", program, lambda text: text.replace("@datadir@", share), 0o755)


def package(kind, name, content):
    if not shutil.which("pkexec"):
        stop("password")
    with tempfile.TemporaryDirectory(prefix="tuxstyle-") as folder:
        path = os.path.join(folder, name)
        with open(path, "wb") as file:
            file.write(content)
        os.chmod(folder, 0o755)  # the one who installs may be another user, such as _apt
        command = ["apt-get", "install", "-y", path] if kind == "deb" else ["zypper", "--non-interactive", "install", "--allow-unsigned-rpm", path] if shutil.which("zypper") else ["dnf", "install", "-y", path]
        code = subprocess.run(["pkexec", *command], stdout=subprocess.DEVNULL).returncode
    if code in (126, 127):
        stop("password")
    if code:
        stop("package")


def main():
    if os.path.exists("/.flatpak-info"):
        stop("flatpak")
    kind = "home" if able() else "deb" if shutil.which("apt-get") else "rpm" if (shutil.which("dnf") or shutil.which("zypper")) and not os.path.exists("/run/ostree-booted") else stop("needs")
    print("step download", flush=True)
    try:
        sums = get("SHA256SUMS", 1 << 16).decode()
        found = next((m for m in (re.fullmatch(r"([0-9a-f]{64}) [ *](" + NAMES[kind] + ")", line.strip()) for line in sums.splitlines()) if m), None)
        if not found:
            stop("failed")
        content = get(found[2], LARGEST, True)
    except (OSError, ValueError):
        stop("network")
    if hashlib.sha256(content).hexdigest() != found[1]:
        stop("damaged")
    print("step install", flush=True)
    try:
        at_home(content) if kind == "home" else package(kind, found[2], content)
    except (OSError, ValueError, tarfile.TarError):
        stop("failed")


main()
