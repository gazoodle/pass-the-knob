# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""What every part of the flasher uses: its one kind of stop, a question, and how sizes and files are named."""
import hashlib
import sys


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
