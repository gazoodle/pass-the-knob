# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""What every part of the flasher uses: its one kind of stop, and how a file is named by what is in it."""
import hashlib


class Problem(Exception):
    """Something said to the person in plain words, which stops what was being done."""


def sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as file:
        while chunk := file.read(1 << 20):
            digest.update(chunk)
    return digest.hexdigest()
