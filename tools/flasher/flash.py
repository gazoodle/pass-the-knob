# /// script
# requires-python = ">=3.10"
# dependencies = ["esptool==5.7.0"]
# ///
# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Makes a Waveshare ESP32-S3 Knob a Pass the Knob, ready to play, or puts it back as it was.

flash.sh and flash.ps1 start it, with uv, which brings its own Python and esptool, so the
computer needs nothing installed. They are files of every release, beside this one:

    curl -fsSL https://github.com/gazoodle/pass-the-knob/releases/latest/download/flash.sh | sh
    irm https://github.com/gazoodle/pass-the-knob/releases/latest/download/flash.ps1 | iex

It does the whole job, in this order:

  1. The main chip, the S3: what it has backed up, then Knob OS written.
  2. The card, reached through Knob OS over the same cable (os/main/cable.h): what is on it
     backed up, then erased and filled with the release's console, film and games.
  3. The second chip, reached by turning the USB-C plug over at the knob: backed up, then its
     firmware written. Waveshare's firmware there doesn't speak to Knob OS, so it can't be
     left as it is.

The knob then starts as Pass the Knob with everything on it, and needs nothing more until the
next release. A backup is a folder in ~/Pass the Knob backups, and putting one back does the
same steps the other way: the card while Knob OS is still there to reach it, then each chip.

KNOB_RELEASE names another release folder, such as the one `tools/release serve` prints.
"""
import hashlib
import os
import sys
import tempfile
import time
import urllib.request
from contextlib import contextmanager
from dataclasses import dataclass
from datetime import datetime
from pathlib import Path

import serial
from esptool.cmds import attach_flash, detect_chip, detect_flash_size, flash_size_bytes, read_flash, reset_chip, run_stub, write_flash
from esptool.util import FatalError
from serial.tools.list_ports import comports

release = os.environ.get("KNOB_RELEASE", "https://github.com/gazoodle/pass-the-knob/releases/latest/download").rstrip("/")
backups = Path.home() / "Pass the Knob backups"
turn_over = "Unplug the knob, turn the USB-C plug over at the knob and plug it back in"


@dataclass
class Chip:
    backup: str  # Its file in a backup.
    firmware: str  # Its whole flash in a release.
    flash: str
    words: str
    speed: int | None  # The second chip's serial bridge corrupts data at 921600 baud. The S3's own USB has no speed.


main_chip, second_chip = "ESP32-S3", "ESP32"  # As esptool names them.
slowest = 115200  # What the second chip's port is slowed to, at most, when it loses data.
chips = {
    main_chip: Chip("main-chip.bin", "knob-os-factory.bin", "16MB", "the knob's main chip", None),
    second_chip: Chip("second-chip.bin", "knob-esp32-factory.bin", "4MB", "the knob's second chip", 460800),
}


class Problem(Exception):
    """Something said to the person in plain words, which stops what was being done."""


def ask(question):
    try:
        return input(question).strip().lower()
    except EOFError:
        sys.exit("\nStopped.")


def sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as file:
        while chunk := file.read(1 << 20):
            digest.update(chunk)
    return digest.hexdigest()


def megabytes(size):
    return f"{size / 1e6:.1f} MB"


def fetch(name, folder):
    path = folder / name.replace("/", "_")
    with urllib.request.urlopen(f"{release}/{name}") as answer, open(path, "wb") as out:
        out.write(answer.read())  # A short read raises: a cut download never reaches the knob.
    return path


# The ports there with no knob plugged in, taken once, at the start. The knob is then whichever
# port has appeared since. Each step can't take its own: turning the plug over means plugging
# it back in, so the knob is often back before the step is read (2026-12-18).
unplugged = None


def plugged_in(plug):
    """The port of the knob, plugged in as `plug` asks."""
    global unplugged
    if unplugged is None:
        ask("Unplug the knob if it is plugged in, and press Enter. ")
        unplugged = {port.device for port in comports()}
    ask(f"{plug}, and press Enter. ")
    while True:
        for _ in range(10):  # A port takes a moment to appear once it is plugged in.
            new = {port.device: port.description for port in comports() if port.device not in unplugged}
            if len(new) == 1:
                break
            time.sleep(0.5)
        if len(new) == 1:
            device, description = new.popitem()
            print(f"Found {device} ({description}).")
            return device
        if new:
            print("More than one port appeared: " + ", ".join(new) + ". Unplug everything but the knob.")
        else:
            print("No new port appeared. Try the other cable, or another USB socket.")
            if sys.platform == "win32":
                print("On Windows the second chip's serial bridge may need its driver.")
        ask("Press Enter to look again, or Ctrl-C to stop. ")


def reach(want, plug):
    """The port of the chip wanted, with its MAC address, asking for the plug to be turned over until it is that one."""
    while True:
        port = plugged_in(plug)
        with detect_chip(port) as found:
            name, mac = found.CHIP_NAME, "".join(f"{byte:02x}" for byte in found.read_mac())
            reset_chip(found, "hard-reset")  # Out of its bootloader, so the firmware on it runs again.
        if name == want:
            return port, mac
        print(f"That is {chips[name].words if name in chips else 'an ' + name}, and this step needs {chips[want].words}.")
        plug = turn_over


@contextmanager
def connected(port):
    with detect_chip(port) as found:
        chip = chips[found.CHIP_NAME]
        esp = run_stub(found)
        if chip.speed:
            esp.change_baud(chip.speed)
        attach_flash(esp)
        if (has := detect_flash_size(esp)) != chip.flash:
            raise Problem(f"That chip has {has} of flash, and the knob's has {chip.flash}. Nothing was changed.")
        yield esp, chip
        reset_chip(esp, "hard-reset")


def steadily(work):
    """Makes `work(esp, chip, ...)` something done to the chip on a port, again and slower each time its port loses data."""
    def done(port, *rest):
        while True:
            chip = None
            try:
                with connected(port) as (esp, chip):
                    return work(esp, chip, *rest)
            except FatalError as fault:
                # The second chip's serial bridge has no way to hold data back, so it loses some
                # when the computer is slow to take it: at 460800 baud in a virtual machine, a
                # backup stopped 4% in (2026-12-18). The main chip's USB has no speed to lower.
                if not (chip and chip.speed and chip.speed > slowest):
                    raise
                chip.speed //= 2
                print(f"\nThe port of {chip.words} lost data ({fault}) Starting that again at {chip.speed} baud, which is slower.")
    return done


# Where both firmwares say what they are: their name, version, when they were built and a hash
# of the build, in the first of the chip's two places for a firmware.
described = (0x10020, 256)


@steadily
def chip_has(esp, chip, image):
    """Whether the chip already runs the firmware in `image`, so nothing need be written."""
    at, size = described
    return esp.read_flash(at, size) == image.read_bytes()[at:at + size]


@steadily
def back_up_chip(esp, chip, folder):
    print(f"Backing up {chip.words}. This takes a few minutes.")
    # Under another name until it is whole, so a backup cut short is never put back.
    part = folder / (chip.backup + ".part")
    read_flash(esp, 0, flash_size_bytes(chip.flash), str(part))
    part.rename(folder / chip.backup)


@steadily
def write_chip(esp, chip, image):
    if image.stat().st_size > flash_size_bytes(chip.flash):
        raise Problem(f"{image.name} is larger than {chip.words}'s flash. Nothing was changed.")
    # The whole chip is erased first, so nothing of the firmware before is left in a part of
    # the flash that the new one uses differently.
    print(f"Writing {chip.words}. This takes a minute or two.")
    write_flash(esp, [(0, str(image))], erase_all=True)


espressif, usb_serial_jtag = 0x303A, 0x1001  # The S3's fixed USB port, which esptool uses, is 0x1001.


def setting_up():
    """The port of a knob that is setting up, which is the S3's own USB controller (os/main/cable.h), or None."""
    return next((p.device for p in comports() if p.vid == espressif and p.pid not in (None, usb_serial_jtag)), None)


def esptool_port():
    """The S3's fixed USB port, by what it is: its name changes as it comes and goes on Linux."""
    return next((p.device for p in comports() if (p.vid, p.pid) == (espressif, usb_serial_jtag)), None)


def opened(device):
    # With its control lines as pyserial leaves them. Told to open esptool's port with both off,
    # it turns them off one after the other, which is esptool's signal to restart the chip: a
    # knob knocked at every few seconds never finished starting (measured on a Mac, 2026-12-18).
    return serial.Serial(device, 115200, timeout=1)


def knock(port, answer):
    """Says `knob card`, and is True if the knob answers with `answer` within 3 seconds."""
    port.write(b"knob card\n")
    asked = time.monotonic()
    while time.monotonic() - asked < 3:
        if port.readline().decode(errors="replace").strip().startswith(answer):
            return True
    return False


elsewhere = "If the computer asks where to connect a USB device, choose this one. In a virtual machine, connect the knob to it from its menu."


class Cable:
    """The card, through Knob OS on the main chip (os/main/cable.h)."""

    def __init__(self, wait=300):
        # Knob OS takes a few seconds to start before it listens on esptool's port. Once it has
        # said `ok card` it restarts into setting up, where its port is a faster one of its own.
        # A knob left setting up by an earlier run is on that port already. Either port may be a
        # while coming, or go as it is being used: a virtual machine asks where each new USB
        # device is to go, and gives it to nobody until it is told (2026-12-18). So this goes
        # round until the knob has answered, however it gets there.
        # What it waits for is said as it changes, so a wait is never taken for a hang.
        said = None

        def say(words):
            nonlocal said
            if words != said:
                print(said := words)

        deadline = time.monotonic() + wait
        while True:
            try:
                if found := setting_up():
                    say(f"The knob is setting up, on {found}. Waiting for it to answer.")
                    self.port = opened(found)
                    if knock(self.port, "knob card ready"):
                        return
                    self.port.close()
                elif found := esptool_port():
                    say(f"The knob is on {found}. Waiting for Knob OS to start.")
                    # Kept open while Knob OS starts, so that nothing done to the port at each
                    # round can disturb the knob. It goes when the knob restarts into setting up.
                    with opened(found) as knob:
                        while not knock(knob, "ok card") and time.monotonic() < deadline:
                            pass
                else:
                    say(f"Waiting for the knob's port. {elsewhere}")
            except (serial.SerialException, OSError) as fault:
                # The port went, or isn't ready to be opened, or this user may not open it.
                say(f"Can't use the knob's port yet ({fault}). Trying again.")
            if time.monotonic() > deadline:
                raise Problem("Knob OS didn't answer over the cable. Is it the main chip, and is the release's Knob OS on it?")
            time.sleep(0.5)

    def line(self, wait=300):
        deadline = time.monotonic() + wait
        said = b""
        while not said.endswith(b"\n"):
            got = self.port.readline()
            if not got:
                # The knob takes what is sent 2 KB at a time, and hands on a last part that
                # ends in a full 64-byte packet only when something follows it. An empty
                # line does, and is no command.
                self.port.write(b"\n")
            said += got
            if time.monotonic() > deadline:
                raise Problem("The knob stopped answering over the cable.")
        return said.decode(errors="replace").strip()

    def ask(self, command):
        self.port.write(command.encode() + b"\n")
        return self.answer()

    def answer(self):
        said = self.line()
        if said.startswith("no "):
            raise Problem(f"The knob said: {said[3:]}.")
        return said[3:] if said.startswith("ok ") else ""

    def files(self):
        self.port.write(b"list\n")
        found = {}
        while (said := self.line()) != "end":
            size, path = said.split(" ", 1)
            found[path] = int(size)
        return found

    def get(self, path, into, moved):
        """Copies a file from the card, checked against the SHA-256 the knob worked out as it read it."""
        left, digest = int(self.ask(f"get {path}")), hashlib.sha256()
        into.parent.mkdir(parents=True, exist_ok=True)
        with open(into, "wb") as file:
            while left:
                chunk = self.port.read(min(left, 1 << 16))
                if not chunk:
                    raise Problem("The knob stopped sending over the cable.")
                file.write(chunk)
                digest.update(chunk)
                left -= len(chunk)
                moved(len(chunk))
        if self.line() != digest.hexdigest():
            raise Problem(f"{path} didn't come across the cable as the knob read it. Run this again.")

    def put(self, local, path, moved):
        self.port.write(f"put {local.stat().st_size} {path}\n".encode())
        with open(local, "rb") as file:
            while chunk := file.read(1 << 16):
                self.port.write(chunk)
                moved(len(chunk))
        self.answer()

    def checked(self, path, local):
        if self.ask(f"sum {path}") != sha256(local):
            raise Problem(f"{path} on the card isn't what was sent. Run this again.")

    def free(self):
        return int(self.ask("space").split()[1])

    def restart(self):
        """Knob OS starts as usual, and esptool's port comes back: its name is the answer, which on Linux may have changed."""
        self.ask("restart")
        self.port.close()
        print(f"The knob is restarting. {elsewhere}")
        deadline = time.monotonic() + 300  # As long as it is given to set up: someone may have to hand the port over.
        while not (found := esptool_port()):
            if time.monotonic() > deadline:
                raise Problem("The knob didn't come back after setting up. Unplug it and plug it in again.")
            time.sleep(0.5)
        return found


class Progress:
    """How much of a copy is done, and how fast it is going, said on one line as it goes."""

    def __init__(self, total):
        self.total, self.done, self.began, self.said = total, 0, time.monotonic(), 0.0

    def __call__(self, moved):
        self.done += moved
        now = time.monotonic()
        if now - self.said > 0.5 or self.done == self.total:
            rate = self.done / max(now - self.began, 0.001)
            print(f"\r  {megabytes(self.done)} of {megabytes(self.total)}, {megabytes(rate)} a second   ", end="", flush=True)
            self.said = now


def same(cable, on_card, path, local):
    """Whether the card's file is the one here: by its size, and then by the knob reading it, which is quicker than sending it."""
    return local.is_file() and on_card.get(path) == local.stat().st_size and cable.ask(f"sum {path}") == sha256(local)


def back_up_card(cable, folder, on_card):
    total = sum(on_card.values())
    print(f"Backing up the card: {len(on_card)} files, {megabytes(total)}.")
    # Under another name until every file is there and checked, as a chip's backup is. What an
    # earlier run that stopped part way had copied is checked and kept.
    part, moved = folder / "card.part", Progress(total)
    for path, size in on_card.items():
        local = part / Path(*path.split("/"))
        if same(cable, on_card, path, local):
            moved(size)
        else:
            cable.get(path, local, moved)
    print()
    part.mkdir(exist_ok=True)  # A card with nothing on it is backed up as an empty folder.
    part.rename(folder / "card")


# What Knob OS itself keeps on a card, which is not a reason to erase it (storage/README.md).
learnt = ("state", "tmp", "welcome")


def others(files, on_card, keep=learnt):
    """Whether the card holds anything but the files wanted and what is in the `keep` folders: something of what the knob was before."""
    wanted = {path for path, _ in files}
    return any(path not in wanted and not path.endswith(".arriving") and path.split("/")[0] not in keep for path in on_card)


def fill_card(cable, files, on_card, keep=learnt):
    """Makes the card hold each (path on the card, file here), and nothing else but what is in the `keep` folders."""
    if others(files, on_card, keep):
        print("Erasing the card. This can take a minute or two.")
        cable.ask("erase")
        on_card = {}

    # A file of the right size is read by the knob to see whether it is the right file, which
    # takes a minute for a full card: said as it goes, so it isn't taken for a hang.
    there = [(path, local) for path, local in files if on_card.get(path) == local.stat().st_size]
    if there:
        print(f"Checking the {len(there)} files already on the card.")
        checked = Progress(sum(local.stat().st_size for _, local in there))
        right = {path for path, local in there if (same(cable, on_card, path, local), checked(local.stat().st_size))[0]}
        print()
        files = [(path, local) for path, local in files if path not in right]
    if not files:
        return print("The card already has every file.")
    total = sum(local.stat().st_size for _, local in files)
    if cable.free() < total:
        raise Problem(f"The card hasn't room for {megabytes(total)}.")
    print(f"Putting {len(files)} files on the card.")
    moved = Progress(total)
    for path, local in files:
        cable.put(local, path, moved)
        cable.checked(path, local)
    print()


def download_release(folder):
    """The release's two whole flashes, and each pack with its place on the card."""
    with urllib.request.urlopen(f"{release}/release") as answer:
        parts = [line.split() for line in answer.read().decode().splitlines() if line.strip()]
    versions = {part[0]: part[1] for part in parts}
    print(f"The release has Knob OS {versions.get('os', '?')}, and {versions.get('esp32', '?')} for the second chip.")
    # Where Knob OS keeps each pack (os/main/packs.cpp, stage()).
    places = {"console": "console.pack", "emit": "assets/emit.pack"}
    packs = [(places.get(part[0], f"games/{part[2]}"), part[2]) for part in parts if part[0] not in ("os", "esp32")]
    names = [chip.firmware for chip in chips.values()] + [name for _, name in packs]
    print(f"Downloading {len(names)} files.")
    got = {name: fetch(name, folder) for name in names}
    print(f"Downloaded {megabytes(sum(path.stat().st_size for path in got.values()))}.\n")
    return {chip: got[chips[chip].firmware] for chip in chips}, [(place, got[name]) for place, name in packs]


def set_up_chip(port, which, image, folder, has):
    """Writes the release's firmware, after a backup if one is kept and hasn't been made. A chip that has it already is left."""
    chip = chips[which]
    if has:
        return print(f"{chip.words[0].upper()}{chip.words[1:]} already has this release's firmware, and is left as it is.")
    if folder and not (folder / chip.backup).exists():
        back_up_chip(port, folder)
    write_chip(port, image)


def install(firmware, packs, keep, first):
    port, mac = reach(main_chip, "Plug the knob in with its USB-C cable" if first else "Unplug that knob and plug in the next one")
    # Every step looks at the knob first and does only what is left to do, so a run that stopped
    # part way is carried on by running this again. A backup that stopped is carried on too:
    # it is the newest folder for this knob with no second chip in it. A knob that is already a
    # Pass the Knob and has no such folder has nothing of what it was left to back up.
    name = f"knob {mac[-6:]}"
    folder, has = None, chip_has(port, firmware[main_chip])
    if keep:
        begun = sorted(path for path in backups.glob(f"* {name}") if not (path / chips[second_chip].backup).exists())
        if begun:
            folder = begun[-1]
            print(f"Carrying on the backup in {folder}")
        elif not has:
            folder = backups / f"{datetime.now():%Y-%m-%d %H%M} {name}"
            folder.mkdir(parents=True)
        else:
            print("This knob is already a Pass the Knob, so there is nothing of what it was to back up.")
    set_up_chip(port, main_chip, firmware[main_chip], folder, has)

    cable = Cable()
    on_card = cable.files()
    # A card with only the release's files on it has nothing of what it was left to keep: a
    # backup carried on after the card was filled copied the release's own packs (2026-12-18).
    if folder and not (folder / "card").is_dir() and others(packs, on_card):
        back_up_card(cable, folder, on_card)
    fill_card(cable, packs, on_card)
    cable.restart()

    print("\nNow the second chip.")
    port, _ = reach(second_chip, turn_over)
    set_up_chip(port, second_chip, firmware[second_chip], folder, chip_has(port, firmware[second_chip]))
    if folder:
        print(f"\nThe backup is in {folder}")


def restore():
    sets = sorted((path for path in backups.glob("*") if any((path / chip.backup).exists() for chip in chips.values())), reverse=True)
    if not sets:
        raise Problem(f"There are no backups in {backups}.")
    for n, folder in enumerate(sets, 1):
        print(f"  {n}. {folder.name}")
    choice = ask("Which one? ")
    if not choice.isdigit() or not 1 <= int(choice) <= len(sets):
        raise Problem("Nothing was put back.")
    folder = sets[int(choice) - 1]

    port, _ = reach(main_chip, "Plug the knob in with its USB-C cable")
    # The card first, while Knob OS is there to reach it: the main chip's own firmware goes back after.
    if (folder / "card").is_dir():
        files = [("/".join(local.relative_to(folder / "card").parts), local) for local in sorted((folder / "card").rglob("*")) if local.is_file()]
        try:
            cable = Cable(wait=60)
        except Problem:
            print("This knob isn't running Knob OS, so its card can't be reached over the cable and is left as it is.")
        else:
            print("Putting the card's backup back.")
            fill_card(cable, files, cable.files(), keep=())
            port = cable.restart()
    if (folder / chips[main_chip].backup).exists():
        write_chip(port, folder / chips[main_chip].backup)
    if (folder / chips[second_chip].backup).exists():
        print("\nNow the second chip.")
        port, _ = reach(second_chip, turn_over)
        write_chip(port, folder / chips[second_chip].backup)
    print("\nThe knob is as it was when it was backed up.")


def main():
    print("Pass the Knob, for a Waveshare ESP32-S3 Knob.\n"
          "  1. Make a knob a Pass the Knob, keeping a backup to put it back as it was\n"
          "  2. Make a knob a Pass the Knob, with no backup (quickest)\n"
          "  3. Put a knob back as it was, from a backup")
    choice = ask("Which? [1] ") or "1"
    if choice == "3":
        return restore()
    if choice not in ("1", "2"):
        raise Problem("Nothing was done.")

    with tempfile.TemporaryDirectory() as folder:
        firmware, packs = download_release(Path(folder))
        first = True
        while True:
            install(firmware, packs, choice == "1", first)
            print("\nDone. Unplug the knob: it starts as Pass the Knob, on its own Wi-Fi, \"Pass the Knob\".\n"
                  "A home network, added at http://192.168.4.1/config from a phone on that Wi-Fi, lets it\n"
                  "find the next release.")
            if ask("\nSet up another knob? [y/N] ") != "y":
                break
            first = False


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.exit("\nStopped.")
    except Problem as problem:
        sys.exit(f"\n{problem}")
    except Exception as e:  # esptool's own errors say what went wrong: show them, not a traceback.
        sys.exit(f"\nThat didn't work: {e}")
