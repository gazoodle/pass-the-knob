# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Prints the original data file as the C array the runtime reads in place of a file:
data.py <glorkz>. Tabs are put back after each line's number, as the original setup did."""
from pathlib import Path
import re
import sys

print('char data_file[] = {')
for line in Path(sys.argv[1]).read_bytes().splitlines(keepends=True):
    line = re.sub(rb'^(-?\d*) +', rb'\1\t', line)
    print(','.join(str(byte) for byte in line) + ',')
print('0};')
