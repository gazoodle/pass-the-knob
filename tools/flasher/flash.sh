#!/bin/sh
# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#
# Starts flash.py, which puts Knob OS on a knob over USB, on a Mac or Linux:
#
#   curl -fsSL https://github.com/gazoodle/pass-the-knob/releases/latest/download/flash.sh | sh
#
# Everything it fetches goes in one folder in the temporary folder: uv, the Python uv brings,
# esptool and flash.py. Nothing is installed, and a second run uses what the first fetched.
set -eu

release="${KNOB_RELEASE:-https://github.com/gazoodle/pass-the-knob/releases/latest/download}"
here="${TMPDIR:-/tmp}/pass-the-knob-flasher"
mkdir -p "$here"
export UV_CACHE_DIR="$here/cache" UV_PYTHON_INSTALL_DIR="$here/python" KNOB_RELEASE="$release"
# Only a Python uv fetched itself: a Mac without its developer tools has a python3 that opens
# an installer when anything runs it.
export UV_MANAGED_PYTHON=1

[ -x "$here/uv" ] || curl -fsSL https://astral.sh/uv/0.13.17/install.sh | env UV_UNMANAGED_INSTALL="$here" sh -s -- -q
# A Mac empties files it hasn't seen read for three days out of the temporary folder and
# leaves their folders, so uv takes a Python that is gone for installed and stops
# (2026-12-29). A Python uv can't find is fetched again, with what was made from it.
"$here/uv" python find 3.13 > /dev/null 2>&1 || rm -rf "$here/python" "$here/cache"
# flash.py and its package, which Python imports from the zip as it is.
for file in flash.py flasher.zip; do curl -fsSL "$release/$file" -o "$here/$file"; done

# Run from `curl | sh`, this script is what arrives on stdin, so flash.py reads its answers
# from the terminal itself. Only flash.py: `exec < /dev/tty` would have the shell read the
# rest of this script from the keyboard.
flash() { "$here/uv" run --quiet --python 3.13 --script "$here/flash.py"; }
if [ -t 0 ]; then flash; else flash < /dev/tty; fi
