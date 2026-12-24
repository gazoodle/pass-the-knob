# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#
# For the tools that build the engine for this computer (tools/test, tools/screens, tools/sim):
# where things are built, the compiler's flags, and the engine's objects. Run from the
# repository's root with `. tools/host.sh`.
out="${TMPDIR:-/tmp}/pass-the-knob-tests"
mkdir -p "$out"
wamr_source=os/managed_components/espressif__wasm-micro-runtime
flags="-std=c++17 -Wall -Wextra -Werror -Iengine -I$wamr_source/core/iwasm/include"

# WAMR, the WebAssembly runtime, is built once and kept. Its source is the copy ESP-IDF fetched
# for Knob OS, so the tests run games on the runtime the knob has.
wamr_library() {
  if [ ! -f "$out/wamr/libiwasm.a" ]; then
    [ -d "$wamr_source" ] || { echo "No WAMR in $wamr_source. Run 'idf.py reconfigure' in os/ once to fetch it." >&2; exit 1; }
    cmake=$(command -v cmake || ls "$HOME"/.espressif/python_env/*/bin/cmake 2>/dev/null | head -1)
    [ -n "$cmake" ] || { echo "No cmake, which building WAMR needs. ESP-IDF's is in ~/.espressif." >&2; exit 1; }
    "$cmake" -S tools/wamr -B "$out/wamr" >"$out/wamr.log" 2>&1 && "$cmake" --build "$out/wamr" >>"$out/wamr.log" 2>&1 ||
      { echo "WAMR didn't build: see $out/wamr.log" >&2; exit 1; }
  fi
  echo "$out/wamr/libiwasm.a"
}

# Compiles the engine and prints its objects, with the libraries they need, for linking.
engine_objects() {
  # The QR library is C, and third-party, so it is not held to our warnings.
  cc -c engine/third_party/qrcodegen/qrcodegen.c -o "$out/qrcodegen.o"
  objects="$out/qrcodegen.o"
  for source in fonts/font_data canvas navigator/navigator navigator/drawing table/table engine/engine engine/menu engine/practice engine/console wasm_game; do
    c++ $flags -c "engine/$source.cpp" -o "$out/$(basename "$source").o"
    objects="$objects $out/$(basename "$source").o"
  done
  echo "$objects $(wamr_library)"
}
