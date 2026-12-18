# /// script
# requires-python = ">=3.10"
# dependencies = ["esptool==5.7.0"]
# ///
# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Puts Knob OS on a Waveshare ESP32-S3 Knob over USB, backs a knob up, or puts a backup back.

flash.sh and flash.ps1 start it, with uv, which brings its own Python and esptool, so the
computer needs nothing installed. They are files of every release, beside this one:

    curl -fsSL https://github.com/gazoodle/pass-the-knob/releases/latest/download/flash.sh | sh
    irm https://github.com/gazoodle/pass-the-knob/releases/latest/download/flash.ps1 | iex

The knob has two chips, and which way round the USB-C plug goes in chooses the one the
computer sees. Both are done, one after the other. A knob as it comes from Waveshare needs
both: the second chip's own firmware doesn't speak to Knob OS, so Knob OS can't update it.
Once both have their firmware, the knob joins a home network at /config and takes the
console and the games from its Update page.

KNOB_RELEASE names another release folder, such as the one `tools/release serve` prints.
"""
import os
import sys
import tempfile
import urllib.request
from datetime import datetime
from pathlib import Path

from esptool.cmds import attach_flash, detect_chip, detect_flash_size, flash_size_bytes, read_flash, reset_chip, run_stub, write_flash
from serial.tools.list_ports import comports

release = os.environ.get("KNOB_RELEASE", "https://github.com/gazoodle/pass-the-knob/releases/latest/download").rstrip("/")
backups = Path.home() / "Pass the Knob backups"

# Each of the knob's chips, as esptool names it: its part in a release, its firmware's whole
# flash, its flash size, its words, and the speed its serial link takes. The second chip is
# behind a serial bridge that corrupts data at 921600 baud. The S3's own USB has no speed.
chips = {
    "ESP32-S3": ("os", "knob-os-factory.bin", "16MB", "the knob's main chip, for Knob OS", None),
    "ESP32": ("esp32", "knob-esp32-factory.bin", "4MB", "the knob's second chip, for Wi-Fi and controllers", 460800),
}


def ask(question):
    try:
        return input(question).strip().lower()
    except EOFError:
        sys.exit("\nStopped.")


def ports():
    return {port.device: port.description for port in comports()}


def plugged_in(unplug, plug):
    """The port of a knob plugged in now, found as the one that wasn't there before."""
    ask(f"{unplug}, and press Enter. ")
    before = ports()
    ask(f"{plug}, and press Enter. ")
    while True:
        new = {device: description for device, description in ports().items() if device not in before}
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


def fetch(name, folder):
    print(f"Downloading {name}...")
    path = folder / name
    with urllib.request.urlopen(f"{release}/{name}") as answer, open(path, "wb") as out:
        out.write(answer.read())  # A short read raises: a cut download never reaches the knob.
    return path


def backup(esp, part, mac, size):
    backups.mkdir(exist_ok=True)
    path = backups / f"{part}-{mac}-{datetime.now():%Y-%m-%d-%H%M}.bin"
    print(f"Backing up {size // 2**20} MB. This takes a few minutes.")
    read_flash(esp, 0, size, str(path))
    print(f"Backed up to {path}")


def restore(esp, part, mac, size):
    found = sorted(path for path in backups.glob(f"{part}-*.bin") if path.stat().st_size == size) if backups.is_dir() else []
    if not found:
        print(f"There are no backups of this chip in {backups}.")
        return False
    for n, path in enumerate(found, 1):
        print(f"  {n}. {path.name}{'  (this knob)' if f'-{mac}-' in path.name else ''}")
    choice = ask("Which one? (Enter for none) ")
    if not choice.isdigit() or not 1 <= int(choice) <= len(found):
        return False
    print("Writing it back. This takes a few minutes.")
    write_flash(esp, [(0, str(found[int(choice) - 1]))])
    return True


def install(esp, firmware):
    with tempfile.TemporaryDirectory() as folder:
        path = fetch(firmware, Path(folder))
        # The whole chip is erased first, so nothing of the firmware before is left in a part of
        # the flash that the new one uses differently.
        print("Erasing the chip and writing the firmware. This takes a minute or two.")
        write_flash(esp, [(0, str(path))], erase_all=True)


def one_chip(port):
    with detect_chip(port) as found:
        name = found.CHIP_NAME
        if name not in chips:
            print(f"That is an {name}, which isn't either of the knob's chips. Nothing was changed.")
            return None
        part, firmware, flash, words, speed = chips[name]
        esp = run_stub(found)
        if speed:
            esp.change_baud(speed)
        attach_flash(esp)
        has = detect_flash_size(esp)
        if has != flash:
            print(f"That {name} has {has} of flash, and the knob's has {flash}. Nothing was changed.")
            return None
        mac = "".join(f"{byte:02x}" for byte in esp.read_mac())
        size = flash_size_bytes(flash)
        print(f"This is {words}.")

        choice = ask("  1. Install the firmware\n  2. Back it up\n  3. Put a backup back\n  4. Leave it as it is\nWhich? ")
        changed = False
        if choice == "1":
            if ask("Back up what it has first? Do, on a knob as it came: Waveshare's firmware can't be downloaded. [Y/n] ") != "n":
                backup(esp, part, mac, size)
            install(esp, firmware)
            changed = True
        elif choice == "2":
            backup(esp, part, mac, size)
        elif choice == "3":
            changed = restore(esp, part, mac, size)
        reset_chip(esp, "hard-reset")
        print("Done." if changed else "Nothing was written.")
        return name


def main():
    try:
        with urllib.request.urlopen(f"{release}/release") as answer:
            listed = dict(line.split()[:2] for line in answer.read().decode().splitlines() if line.strip())
    except OSError as e:
        sys.exit(f"The release at {release} can't be read: {e}")
    print(f"Pass the Knob: Knob OS {listed.get('os', '?')}, second chip {listed.get('esp32', '?')}.\n"
          "This puts its firmware on a Waveshare ESP32-S3 Knob, or backs one up.\n")

    done = set()
    # Which way round the plug goes in at the knob chooses the chip, so the other chip is
    # reached by turning the plug over: one step, said once.
    unplug, plug = "Unplug the knob if it is plugged in", "Plug the knob in with its USB-C cable"
    while True:
        name = one_chip(plugged_in(unplug, plug))
        if name:
            done.add(name)
        if done == set(chips):
            break
        other = "the second chip" if "ESP32-S3" in done else "the main chip" if "ESP32" in done else "the knob again"
        if ask(f"\nNow {other}? [Y/n] ") == "n":
            break
        unplug, plug = "Unplug the knob from its end of the cable and turn the USB-C plug over", "Plug it back in"

    print("\nWhen both chips have their firmware, the knob starts on its own Wi-Fi, \"Pass the Knob\".\n"
          "Join it on a phone, add your home network at http://192.168.4.1/config, and install\n"
          "the games from the Update page in the knob's round.")


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.exit("\nStopped.")
    except Exception as e:  # esptool's own errors say what went wrong: show them, not a traceback.
        sys.exit(f"\nThat didn't work: {e}")
