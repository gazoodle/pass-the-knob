# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""The knob's two chips, through esptool: finding the one wanted, backing it up and writing it."""
import sys
import time
from contextlib import contextmanager
from dataclasses import dataclass

from esptool.cmds import attach_flash, detect_chip, detect_flash_size, flash_size_bytes, read_flash, reset_chip, run_stub, write_flash
from esptool.util import FatalError
from serial.tools.list_ports import comports

from .common import Problem
from .speak import ask, bar, good, mind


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
            good(f"Found {device} ({description}).")
            return device
        if new:
            mind("More than one port appeared: " + ", ".join(new) + ". Unplug everything but the knob.")
        else:
            mind("No new port appeared. The cable may be one that only charges, so try another, or another\n"
                  "USB socket. In a virtual machine, connect the knob to it from its menu.")
            if sys.platform == "win32":
                mind("On Windows the second chip's serial bridge, a WCH CH340, needs WCH's driver, CH341SER:\n"
                      "Device Manager shows it as \"USB Serial\" with a warning until it is installed.")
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
        mind(f"That is {chips[name].words if name in chips else 'an ' + name}, and this step needs {chips[want].words}.")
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
                mind(f"The port of {chip.words} lost data ({fault}) Starting that again at {chip.speed} baud, which is slower.")
    return done


def named(chip):
    """The chip's words as a sentence begins with them."""
    return chip.words[0].upper() + chip.words[1:]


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
    # Under another name until it is whole, so a backup cut short is never put back.
    part = folder / (chip.backup + ".part")
    with bar(f"Backing up {chip.words}"):
        read_flash(esp, 0, flash_size_bytes(chip.flash), str(part))
    part.rename(folder / chip.backup)
    good(f"{named(chip)} is backed up.")


@steadily
def write_chip(esp, chip, image):
    if image.stat().st_size > flash_size_bytes(chip.flash):
        raise Problem(f"{image.name} is larger than {chip.words}'s flash. Nothing was changed.")
    # The whole chip is erased first, so nothing of the firmware before is left in a part of
    # the flash that the new one uses differently.
    with bar(f"Writing {chip.words}"):
        write_flash(esp, [(0, str(image))], erase_all=True)
    good(f"{named(chip)} is written.")


def set_up_chip(port, which, image, folder, has):
    """Writes the release's firmware, after a backup if one is kept and hasn't been made. A chip that has it already is left."""
    chip = chips[which]
    if has:
        return good(f"{named(chip)} already has this release's firmware, and is left as it is.")
    if folder and not (folder / chip.backup).exists():
        back_up_chip(port, folder)
    write_chip(port, image)
