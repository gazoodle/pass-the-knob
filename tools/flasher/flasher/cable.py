# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""The knob's card, by commands to Knob OS over the main chip's USB cable (os/main/cable.h)."""
import hashlib
import sys
import time

import serial
from serial.tools.list_ports import comports

from .common import Problem, sha256
from .speak import good, waiting


espressif, usb_serial_jtag = 0x303A, 0x1001  # The S3's fixed USB port, which esptool uses, is 0x1001.


def setting_up():
    """The port of a knob that is setting up, which is the S3's own USB controller (os/main/cable.h), or None."""
    return next((p.device for p in comports() if p.vid == espressif and p.pid not in (None, usb_serial_jtag)), None)


def esptool_port():
    """The S3's fixed USB port, by what it is: its name changes as it comes and goes on Linux."""
    return next((p.device for p in comports() if (p.vid, p.pid) == (espressif, usb_serial_jtag)), None)


def opened(device):
    # As esptool opens a port (its loader.py), because what restarts the chip differs by system.
    # On Windows the control lines must be off before the port opens, or opening it restarts
    # the chip: the port then goes, the flasher opened it again, and the knob never finished
    # starting (2026-12-18). On a Mac it is the other way about: told to open with both off,
    # pyserial turns them off one after the other, which is the signal to restart, and that
    # did the same there on the same day. A Mac and Linux are left as pyserial opens them.
    port = serial.Serial()
    port.port, port.baudrate, port.timeout = device, 115200, 1
    if sys.platform == "win32":
        port.rts = port.dtr = False
    port.open()
    return port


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
        with waiting("Looking for the knob.") as say:
            self.reached(say, time.monotonic() + wait)
        good("Knob OS answered, and the knob is setting up.")

    def reached(self, say, deadline):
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
        deadline = time.monotonic() + 300  # As long as it is given to set up: someone may have to hand the port over.
        with waiting(f"The knob is restarting. {elsewhere}"):
            while not (found := esptool_port()):
                if time.monotonic() > deadline:
                    raise Problem("The knob didn't come back after setting up. Unplug it and plug it in again.")
                time.sleep(0.5)
        good("The knob has restarted.")
        return found
