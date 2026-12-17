# Licensing and release notices

The original Pass the Knob software is available under the
[PolyForm Noncommercial Licence 1.0.0](../LICENSE). This covers our firmware, engine,
games, web pages, tools, original integration work and the three [Yule paintings](../games/yule/web/src/)
(`christmas-room.webp`, `christmas-sleigh.webp` and `christmas-train.webp`).
The [additional permission for preloaded Knobs](../PRELOADED-KNOBS.md) allows
hardware sales with credit to Pass the Knob by Gazoodle and honest attribution.
The same file permits playing anywhere, including at a venue that owns a Knob
and at a games night someone is paid to run.
The [README](../README.md#licence)
explains the intent. The licence text is the unmodified [official download](https://polyformproject.org/licenses/noncommercial/1.0.0.txt).

For new first-party source files, put the following in a comment appropriate to the
language, after any interpreter directive or HTML doctype.

```text
Copyright (c) 2026 Gazoodle
SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
```

Give anyone receiving a copy the terms or the [official licence URL](https://polyformproject.org/licenses/noncommercial/1.0.0)
and any applicable `Required Notice:` lines. The URL is on the Knob's About page.
[tools/pack](../tools/pack) puts LICENSE and PRELOADED-KNOBS.md in each console
and game archive. [tools/release](../tools/release) puts both beside the firmware downloads.
If distributing a firmware image separately, include the terms or URL with it.

## Exceptions and upstream credits

Keep original terms, credits and notices with third-party material. Check the licence
of the particular files before importing code. In particular, the ESPHome licence
distinguishes its MIT Python model from GPL-covered C++.

| Material | Terms and provenance |
| --- | --- |
| Display initialisation | The [panel table](../os/main/panel_init.c) retains ESPHome's MIT notice. The 181 model entries match JC3636W518V2 in [ESPHome's Python source](https://github.com/esphome/esphome/blob/2026.10.0/esphome/components/mipi_spi/models/jc.py). [ESPHome licence](https://github.com/esphome/esphome/blob/2026.10.0/LICENSE) |
| Rotary decoder | The [Knob driver](../os/main/knob.cpp) credits the Espressif decoder in the [Waveshare demo](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8), `ESP-IDF/04_Encoder_Test/components/user_encoder_bsp/src/bidi_switch_knob.c`. Retain the original credits and [Apache 2.0 terms](../LICENSES/Apache-2.0.txt) alongside the terms for our modifications. |
| QR codes | Project Nayuki's [QR Code generator](../engine/third_party/qrcodegen/README.md) retains its MIT licence in the C source and header. |
| Dial and Cave fonts | Roboto and Noto Emoji keep the [SIL Open Font License 1.1](../engine/fonts/OFL.txt). Preserve it with the generated font data. |
| Colossal Cave | The Adventure port and data come from BSD Games 2.17. Keep the [runtime notices and source pin](../games/colossal-cave/runtime/NOTICE). The [Cave pack](../games/colossal-cave/prepare-pack) includes NOTICE and font-OFL.txt. |

## The notices that go with a download

[tools/notices](../tools/notices) writes them, from each library's own licence files, and
writes none of the words itself.

| Download | Its notices | What they cover |
| --- | --- | --- |
| Both firmwares, and the whole flashes with their bootloaders | `THIRD-PARTY-NOTICES.txt` beside them in a release | ESP-IDF with its own account of the third-party code in it and in the chips' ROM, Newlib, FreeRTOS, lwIP, wpa_supplicant, Mbed TLS, HTTP Parser, cJSON, FatFs, the TLSF allocator, Apache NimBLE, WAMR and Espressif's other managed components, the panel table, the QR Code generator and the fonts |
| The console's pack | `NOTICES.txt` in the pack | React, React DOM, Scheduler, Vite and Rolldown |
| A game's pack | `NOTICES.txt` in the pack | wasi-libc with musl, LLVM's libc++, libc++abi and compiler-rt ([the texts](../LICENSES/wasm-runtime/README.md)), Vite and Rolldown |

For the firmwares it reads the link maps of the release builds, so it lists what was linked,
and it stops at a library it can't account for. A new component is then noticed at the next
release and not after it.

## Checked on 2026-12-17

1. Both firmwares' link maps: every library is ESP-IDF's, one ESP-IDF lists, a managed
   component with its own licence file, the compiler's runtime or ours. libgcc and libstdc++
   are under GPL 3 with the GCC Runtime Library Exception, which asks nothing of a program
   they are linked into.
2. The built pages: React's notice is stripped from the built kit, which is why the pack
   carries it. Nothing else is bundled but a few lines of Vite's.
3. The games' modules: link maps of three games showed wasi-libc, libc++, libc++abi and
   compiler-rt's builtins. There is no audio in any pack.
4. A release folder made from the release builds: every pack has `LICENSE`,
   `PRELOADED-KNOBS.md`, `NOTICES.txt` and its version.

## Where the content came from (owner, 2026-12-17)

Everything original here was written for Pass the Knob. Every picture was made by the owner
with Codex, but for [the photograph of the board](twiddle/waveshare.png), which is
Waveshare's and is credited in the README. The questions were written by Claude Fable 5.2
and Codex Astra 6.3, checked by Claude Opus 5.5, and some by the owner.

## Still to check

- The TLSF allocator's source in ESP-IDF names its licence, BSD 3-clause, and its holder,
  and carries no licence text, so the notices have those words only.
- The firmware's fallback pages and the console's pack on a knob with no internet access.
- A phone can't read the notices from the knob: they are in the packs and beside the
  downloads. The About page gives the licence's address.
