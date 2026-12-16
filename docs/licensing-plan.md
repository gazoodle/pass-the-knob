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

## Before publishing downloads

The project licence covers our contribution. The following checks remain part of
preparing a distribution.

1. Rebuild both firmware images from the release revision. Check their link maps,
   bootloaders if shipped, toolchain runtime terms, radio and Xtensa HAL archives,
   WAMR and managed components. Include the applicable notices and upstream licence
   texts with the images. Start with the [ESP-IDF licence inventory](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32s3/COPYRIGHT.html).
2. Check the [browser kit](../web/kit/vite.config.js) and [game pages](../vite.page.js)
   for bundled React, React DOM, Scheduler, Rolldown and Vite code. Include the applicable
   notices with the packs and make them accessible to phone browsers.
3. Check the [WASM build](../tools/wasm) for linked [WASI libc](https://github.com/WebAssembly/wasi-libc/blob/main/LICENSE),
   C++ runtime and [LLVM](https://llvm.org/LICENSE.txt) contributions. Include the applicable
   texts with each game. Check the provenance of the shipped art, audio and question content.
4. Extract the finished downloads and check their notices and versions. Check the
   firmware fallback pages and the console pack on a device with no internet access.
