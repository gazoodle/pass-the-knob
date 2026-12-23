# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""How the flasher speaks, in one place: a heading for each step, what was done, what to mind,
a question, one bar for everything that is copied and one spinner for everything waited for.

Colour says what a line is: blue for a step, green for something done, yellow for what the
person is asked to do or to mind, red for what stopped it. Nothing is said in colour alone,
so it reads the same pasted into a message.

Rich draws it, which esptool brings. Text is never read as Rich's markup, because a port's
name, a fault and a question's "[y/N]" all hold square brackets.
"""
import os
import subprocess
import sys
from contextlib import contextmanager

from esptool.logger import TemplateLogger, log
from rich.console import Console
from rich.panel import Panel
from rich.progress import (
    BarColumn, DownloadColumn, Progress, SpinnerColumn, TaskProgressColumn, TextColumn, TimeRemainingColumn, TransferSpeedColumn,
)
from rich.table import Column
from rich.text import Text
from rich.theme import Theme

# Rich's own colours for a bar's figures include red, which here means that something stopped.
console = Console(highlight=False, theme=Theme({
    "progress.download": "default", "progress.data.speed": "default", "progress.percentage": "default",
    "progress.remaining": "dim", "bar.complete": "cyan", "bar.finished": "green", "bar.pulse": "cyan",
}))

# A console that isn't UTF-8, as Windows' older one isn't, can't show a tick.
tick = "✔" if (console.encoding or "").lower().startswith("utf") else "ok"
spinner = "line"  # - \ | /, which every console can show.


# A sound whenever the person is wanted, so the window needn't be watched (owner, 2026-12-23):
# a Mac's and Windows' own sounds, and the terminal's bell anywhere else or if one won't play.
sounds = {"ask": ("Glass", "chimes"), "done": ("Hero", "tada"), "stopped": ("Basso", "chord")}


def sound(kind):
    mac, windows = sounds[kind]
    try:
        if sys.platform == "darwin":
            subprocess.Popen(["afplay", f"/System/Library/Sounds/{mac}.aiff"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        elif sys.platform == "win32":
            import winsound
            # Not waited for, and with no beep of Windows' own if the file isn't there.
            winsound.PlaySound(rf"{os.environ['WINDIR']}\Media\{windows}.wav",
                               winsound.SND_FILENAME | winsound.SND_ASYNC | winsound.SND_NODEFAULT)
        else:
            console.bell()
    except (OSError, KeyError, RuntimeError):
        console.bell()


def step(title):
    console.print()
    console.rule(Text(title, style="bold cyan"), align="left", style="cyan")


def say(words=""):
    console.print(words, markup=False)


def good(words):
    console.print(Text.assemble((f"{tick} ", "green"), words))


def mind(words):
    console.print(words, style="yellow", markup=False)


def ask(question):
    sound("ask")
    try:
        return console.input(Text(question, style="bold yellow")).strip().lower()
    except EOFError:
        sys.exit("\nStopped.")


def choose(title, choices):
    """A numbered list under a title: asking which is the caller's."""
    console.print(Text(title, style="bold"))
    for n, choice in enumerate(choices, 1):
        console.print(Text.assemble((f"  {n}. ", "bold cyan"), choice))


def finished(words):
    sound("done")
    console.print()
    console.print(Panel(Text(words), border_style="green", expand=False))


def stopped(words):
    sound("stopped")
    console.print()
    console.print(words, style="bold red", markup=False)


def megabytes(size):
    return f"{size / 1e6:.1f} MB"


def files(count):
    return "1 file" if count == 1 else f"{count} files"


# What esptool says of how far it has got goes to whichever bar is open.
to_bar = None


@contextmanager
def bar(words, total=None, sizes=True):
    """A bar for something copied, with the time left. It is given how much has moved as it goes.

    With no total it is esptool's work, which says how far it has got itself: until it does,
    as while a chip is erased, the bar only shows that something is happening.
    """
    global to_bar
    # Only the bar gives way in a narrow window: a figure broken over two lines can't be read.
    whole = lambda: Column(no_wrap=True)  # noqa: E731
    measured = [DownloadColumn(table_column=whole()), TransferSpeedColumn(table_column=whole())] if sizes and total \
        else [TaskProgressColumn(table_column=whole())]
    columns = [SpinnerColumn(spinner, finished_text=Text(tick, style="green")),
               TextColumn("{task.description}", markup=False, table_column=whole()),
               BarColumn(bar_width=None), *measured, TimeRemainingColumn(table_column=whole())]
    with Progress(*columns, console=console) as progress:
        task = progress.add_task(words, total=total)
        to_bar = lambda done, of: progress.update(task, completed=done, total=of)  # noqa: E731
        try:
            yield lambda moved: progress.advance(task, moved)
        finally:
            to_bar = None


@contextmanager
def waiting(words):
    """A spinner for a wait with no measure. What is waited for can be said again as it changes."""
    with console.status(Text(words), spinner=spinner) as status:
        yield lambda words: status.update(Text(words))


class Esptool(TemplateLogger):
    """esptool's own lines are left out, but for its warnings, its errors and how far it has got."""

    def print(self, *args, **kwargs):
        pass

    def note(self, message):
        pass

    def warning(self, message):
        mind(message)

    def error(self, message):
        stopped(message)

    def stage(self, finish=False):
        pass

    def progress_bar(self, cur_iter, total_iters, prefix="", suffix="", bar_length=30):
        if to_bar and total_iters > 0:
            to_bar(cur_iter, total_iters)

    def set_verbosity(self, verbosity):
        pass


# KNOB_VERBOSE leaves esptool saying everything, for a knob that won't be flashed.
if not os.environ.get("KNOB_VERBOSE"):
    log.set_logger(Esptool())  # pyright: ignore[reportAttributeAccessIssue]
