# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""What is done with the card over the cable: backing it up, and making it hold a set of files."""
from pathlib import Path

from .common import Problem, sha256
from .speak import bar, files as counted, good, megabytes, say, waiting


def same(cable, on_card, path, local):
    """Whether the card's file is the one here: by its size, and then by the knob reading it, which is quicker than sending it."""
    return local.is_file() and on_card.get(path) == local.stat().st_size and cable.ask(f"sum {path}") == sha256(local)


def back_up_card(cable, folder, on_card):
    total = sum(on_card.values())
    say(f"The card has {counted(len(on_card))}, {megabytes(total)}.")
    # Under another name until every file is there and checked, as a chip's backup is. What an
    # earlier run that stopped part way had copied is checked and kept.
    part = folder / "card.part"
    with bar("Backing up the card", total) as moved:
        for path, size in on_card.items():
            local = part / Path(*path.split("/"))
            if same(cable, on_card, path, local):
                moved(size)
            else:
                cable.get(path, local, moved)
    part.mkdir(exist_ok=True)  # A card with nothing on it is backed up as an empty folder.
    part.rename(folder / "card")
    good("The card is backed up.")


# What Knob OS itself keeps on a card, which is not a reason to erase it (storage/README.md):
# three folders, and the log it saves when it restarts itself (os/main/diag.cpp). A card that
# was complete but for that log was erased and filled again (2026-12-18).
learnt = ("state", "tmp", "welcome", "last-run.log")


def others(files, on_card, keep=learnt):
    """Whether the card holds anything but the files wanted and what is in the `keep` folders: something of what the knob was before."""
    wanted = {path for path, _ in files}
    return any(path not in wanted and not path.endswith(".arriving") and path.split("/")[0] not in keep for path in on_card)


def fill_card(cable, files, on_card, keep=learnt):
    """Makes the card hold each (path on the card, file here), and nothing else but what is in the `keep` folders."""
    if others(files, on_card, keep):
        with waiting("Erasing the card. This can take a minute or two."):
            cable.ask("erase")
        good("The card is erased.")
        on_card = {}

    # A file of the right size is read by the knob to see whether it is the right file, which
    # takes a minute for a full card: said as it goes, so it isn't taken for a hang.
    there = [(path, local) for path, local in files if on_card.get(path) == local.stat().st_size]
    if there:
        with bar(f"Checking {counted(len(there))} already on the card", sum(local.stat().st_size for _, local in there)) as checked:
            right = {path for path, local in there if (same(cable, on_card, path, local), checked(local.stat().st_size))[0]}
        files = [(path, local) for path, local in files if path not in right]
    if not files:
        return good("The card already has every file.")
    total = sum(local.stat().st_size for _, local in files)
    if cable.free() < total:
        raise Problem(f"The card hasn't room for {megabytes(total)}.")
    with bar(f"Putting {counted(len(files))} on the card", total) as moved:
        for path, local in files:
            cable.put(local, path, moved)
            cable.checked(path, local)
    good(f"The card has {counted(len(files))} more, each checked.")
