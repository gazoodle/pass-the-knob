# /// script
# requires-python = ">=3.10"
# dependencies = ["esptool==5.7.0", "rich>=13"]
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

Two more are for someone who makes Knobs to give (tools/gift is the owner's use of them):
KNOB_CARD names a folder whose files go on the card too, such as a welcome/, and KNOB_MADE a
command that is run once the main chip is written, with the chip's port and its address after
it. If the command fails, so does the flasher.
"""
import os
import shlex
import subprocess
import sys
import tempfile
import urllib.request
from datetime import datetime
from pathlib import Path

# The rest of it is the package beside this file: a folder in the repository, and flasher.zip
# in a release, whose files have no folders. Python imports from the zip as it is.
sys.path.insert(0, str(Path(__file__).with_name("flasher.zip")))

from flasher import (  # noqa: E402
    Cable, Problem, ask, back_up_card, bar, chip_has, chips, choose, fill_card, finished, good, main_chip, megabytes,
    mind, others, reach, say, second_chip, set_up_chip, step, stopped, turn_over, write_chip,
)

published = "https://github.com/gazoodle/pass-the-knob/releases/latest/download"
release = os.environ.get("KNOB_RELEASE", published).rstrip("/")
# What is downloaded from GitHub is kept between runs (owner, 2026-12-23, after 145 MB took nine
# minutes twice in an evening), beside what flash.sh keeps. Only GitHub's: a published version
# never changes, and a stand-in may serve another build under the same version.
kept = Path(tempfile.gettempdir()) / "pass-the-knob-flasher" / "downloads" if release == published else None


backups = Path.home() / "Pass the Knob backups"


def fetch(name, version, folder):
    """A release's file: a folder for each, with the file named by its version, so one fetched before is not fetched again."""
    path = folder / name.replace("/", "_") / version
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        for old in path.parent.iterdir():  # An earlier version of it, or a download that was cut short.
            old.unlink()
        arriving = path.with_name(f"{version}.arriving")
        with urllib.request.urlopen(f"{release}/{name}") as answer:
            arriving.write_bytes(answer.read())  # A short read raises: a cut download never reaches the knob.
        arriving.replace(path)
    return path


def download_release(folder):
    """The release's two whole flashes, and each pack with its place on the card."""
    with urllib.request.urlopen(f"{release}/release") as answer:
        parts = [line.split() for line in answer.read().decode().splitlines() if line.strip()]
    versions = {part[0]: part[1] for part in parts}
    step("The release")
    say(f"It has Knob OS {versions.get('os', '?')}, and {versions.get('esp32', '?')} for the second chip.")
    # Where Knob OS keeps each pack (os/main/packs.cpp, stage()).
    places = {"console": "console.pack", "emit": "assets/emit.pack"}
    packs = [(places.get(part[0], f"games/{part[2]}"), part[2]) for part in parts if part[0] not in ("os", "esp32")]
    names = [chip.firmware for chip in chips.values()] + [name for _, name in packs]
    # A whole flash has its firmware's version: knob-os-factory.bin is knob-os.bin's.
    of = {part[2]: part[1] for part in parts}
    version = {name: of[name.replace("-factory", "")] for name in names}
    new = [name for name in names if not (folder / name / version[name]).exists()]
    if new:
        with bar(f"Downloading {len(new)} of its {len(names)} files", len(new), sizes=False) as fetched:
            for name in new:
                fetch(name, version[name], folder)
                fetched(1)
        good(f"Downloaded {megabytes(sum((folder / name / version[name]).stat().st_size for name in new))}.")
    else:
        good("All of it is here from an earlier run.")
    got = {name: fetch(name, version[name], folder) for name in names}
    return {chip: got[chips[chip].firmware] for chip in chips}, [(place, got[name]) for place, name in packs]


def install(firmware, packs, keep, first):
    step("1 of 3  The main chip")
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
            say(f"Carrying on the backup in {folder}")
        elif not has:
            folder = backups / f"{datetime.now():%Y-%m-%d %H%M} {name}"
            folder.mkdir(parents=True)
        else:
            say("This knob is already a Pass the Knob, so there is nothing of what it was to back up.")
    set_up_chip(port, main_chip, firmware[main_chip], folder, has)
    if made := os.environ.get("KNOB_MADE"):
        if subprocess.run([*shlex.split(made), port, mac]).returncode != 0:
            raise Problem("The command in KNOB_MADE failed, so this knob isn't finished. Run this again.")

    step("2 of 3  The card")
    cable = Cable()
    on_card = cable.files()
    # A card with only the release's files on it has nothing of what it was left to keep: a
    # backup carried on after the card was filled copied the release's own packs (2026-12-18).
    if folder and not (folder / "card").is_dir() and others(packs, on_card):
        back_up_card(cable, folder, on_card)
    fill_card(cable, packs, on_card)
    cable.restart()

    step("3 of 3  The second chip")
    port, _ = reach(second_chip, turn_over)
    set_up_chip(port, second_chip, firmware[second_chip], folder, chip_has(port, firmware[second_chip]))
    return folder


def restore():
    sets = sorted((path for path in backups.glob("*") if any((path / chip.backup).exists() for chip in chips.values())), reverse=True)
    if not sets:
        raise Problem(f"There are no backups in {backups}.")
    choose("The backups", [folder.name for folder in sets])
    choice = ask("Which one? ")
    if not choice.isdigit() or not 1 <= int(choice) <= len(sets):
        raise Problem("Nothing was put back.")
    folder = sets[int(choice) - 1]

    step("The card")
    port, _ = reach(main_chip, "Plug the knob in with its USB-C cable")
    # The card first, while Knob OS is there to reach it: the main chip's own firmware goes back after.
    if (folder / "card").is_dir():
        files = [("/".join(local.relative_to(folder / "card").parts), local) for local in sorted((folder / "card").rglob("*")) if local.is_file()]
        try:
            cable = Cable(wait=60)
        except Problem:
            mind("This knob isn't running Knob OS, so its card can't be reached over the cable and is left as it is.")
        else:
            fill_card(cable, files, cable.files(), keep=())
            port = cable.restart()
    if (folder / chips[main_chip].backup).exists():
        step("The main chip")
        write_chip(port, folder / chips[main_chip].backup)
    if (folder / chips[second_chip].backup).exists():
        step("The second chip")
        port, _ = reach(second_chip, turn_over)
        write_chip(port, folder / chips[second_chip].backup)
    finished("The knob is as it was when it was backed up.")


def main():
    say()
    choose("Pass the Knob, for a Waveshare ESP32-S3 Knob", [
        "Make a knob a Pass the Knob, keeping a backup to put it back as it was",
        "Make a knob a Pass the Knob, with no backup (quickest)",
        "Put a knob back as it was, from a backup",
    ])
    choice = ask("Which? [1] ") or "1"
    if choice == "3":
        return restore()
    if choice not in ("1", "2"):
        raise Problem("Nothing was done.")

    with tempfile.TemporaryDirectory() as folder:
        firmware, packs = download_release(kept or Path(folder))
        if more := os.environ.get("KNOB_CARD"):
            packs += [("/".join(local.relative_to(more).parts), local) for local in sorted(Path(more).rglob("*")) if local.is_file()]
        first = True
        while True:
            folder = install(firmware, packs, choice == "1", first)
            finished("Done. Unplug the knob: it starts as Pass the Knob, on its own Wi-Fi, \"Pass the Knob\".\n"
                     "A home network, added at http://192.168.4.1/config from a phone on that Wi-Fi, lets it\n"
                     "find the next release."
                     + (f"\n\nIts backup is in {folder}" if folder else ""))
            if ask("Set up another knob? [y/N] ") != "y":
                break
            first = False


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.exit("\nStopped.")
    except Problem as problem:
        stopped(problem)
        sys.exit(1)
    except Exception as e:  # esptool's own errors say what went wrong: show them, not a traceback.
        stopped(f"That didn't work: {e}")
        sys.exit(1)
