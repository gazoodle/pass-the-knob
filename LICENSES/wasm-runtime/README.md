# The licences of what wasi-sdk links into a game

Every game's module is compiled by wasi-sdk 35 (`tools/wasm`), which links parts of these
into it. `tools/notices` puts the texts in each game's pack.

| File here | From |
| --- | --- |
| `wasi-libc-LICENSE`, `-MIT`, `-APACHE`, `-APACHE-LLVM` | [wasi-libc](https://github.com/WebAssembly/wasi-libc) at the tag `wasi-sdk-35` |
| `musl-COPYRIGHT` | `libc-top-half/musl/COPYRIGHT` there |
| `libcxx-LICENSE.TXT`, `libcxxabi-LICENSE.TXT`, `compiler-rt-LICENSE.TXT` | [LLVM](https://github.com/llvm/llvm-project) at `5b10d2d74929eae78912771222c9855af97496f4`, the commit wasi-sdk 35's clang names |

Fetched on 2026-12-17 and not changed. A new wasi-sdk needs them fetched again.
