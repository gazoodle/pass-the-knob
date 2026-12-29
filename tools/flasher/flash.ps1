# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#
# Starts flash.py, which puts Knob OS on a knob over USB, on Windows, in PowerShell:
#
#   irm https://github.com/gazoodle/pass-the-knob/releases/latest/download/flash.ps1 | iex
#
# Everything it fetches goes in one folder in the temporary folder: uv, the Python uv brings,
# esptool and flash.py. Nothing is installed, and a second run uses what the first fetched.
# It is one block, so that its variables and its stopping at an error don't stay in the
# PowerShell it was pasted into. The UV_ settings do, until that window is closed.
& {
    $ErrorActionPreference = 'Stop'
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

    $release = if ($env:KNOB_RELEASE) { $env:KNOB_RELEASE } else { 'https://github.com/gazoodle/pass-the-knob/releases/latest/download' }
    $here = Join-Path $env:TEMP 'pass-the-knob-flasher'
    New-Item -ItemType Directory -Force -Path $here | Out-Null
    $env:UV_CACHE_DIR = Join-Path $here 'cache'
    $env:UV_PYTHON_INSTALL_DIR = Join-Path $here 'python'
    $env:UV_MANAGED_PYTHON = '1'  # Windows's own python.exe may be a stub that opens the Store.
    $env:KNOB_RELEASE = $release

    $uv = Join-Path $here 'uv.exe'
    if (-not (Test-Path $uv)) {
        # uv's installer in a PowerShell of its own. It ends with `exit` when anything is
        # wrong, which closed the window this was pasted into (2026-12-18), and it refuses
        # the execution policy Windows starts with, which only that PowerShell is given.
        $env:UV_UNMANAGED_INSTALL = $here
        powershell -NoProfile -ExecutionPolicy Bypass -Command "irm https://astral.sh/uv/0.13.17/install.ps1 | iex"
        if (-not (Test-Path $uv)) { throw "uv could not be fetched, so nothing was done. What its installer said is above." }
    }
    # Windows may clear files out of the temporary folder and leave their folders, as a Mac
    # does (flash.sh), so a Python uv can't find is fetched again, with what was made from
    # it. In a block of its own, because what uv says of the fault would stop this one.
    & { $ErrorActionPreference = 'Continue'; & $uv python find 3.13 2>&1 | Out-Null }
    if ($LASTEXITCODE) {
        Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $env:UV_PYTHON_INSTALL_DIR, $env:UV_CACHE_DIR
    }
    # flash.py and its package, which Python imports from the zip as it is.
    foreach ($file in 'flash.py', 'flasher.zip') {
        Invoke-WebRequest -UseBasicParsing "$release/$file" -OutFile (Join-Path $here $file)
    }
    $script = Join-Path $here 'flash.py'
    & $uv run --quiet --python 3.13 --script $script
}
