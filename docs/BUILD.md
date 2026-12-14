# Khwarizmi - Full Release v0.86 - Build

## Layout
- `canonical/` - the Khwarizmi sources, deduplicated: one file per name, no _1/_2 copies.
- `c/` - original C sources: `khwarizmi_core.c`, `kh_decimal.c`.
- `build/` - `patch_array_cap.py`, `verify_exports.js`.
- `.github/workflows/build-wasm.yml` - the workflow (GitHub only runs it from there).
- `MANIFEST-KH512.json` - KH-512 hash of every file in this release.

## How to build the WASM
1. Copy this whole folder to the repo root (or run the workflow from this layout).
2. Run the `Build Khwarizmi WASM` workflow.
3. The workflow patches `c/khwarizmi_core.c` with `build/patch_array_cap.py`,
   compiles it together with `c/kh_decimal.c`, and verifies the 22 Khwarizmi exports.

## What changed vs the pre-WASM release (and why)
- Arrays are CHUNKED: each KhArray holds 64 items; a big list is an outer array
  pointing at chunk arrays. The earlier patch wrongly grew the chunk to 32768,
  so 256 arrays reserved 32768 slots each even when empty -> the linker
  demanded 477 MB and the build failed with "initial memory too small".
- This release keeps chunk size 64 and grows only the chunk COUNT
  (256 -> 4096; a 17000-item list needs 266 chunks) and the number heap
  (64 KB -> 1 MB; 17000 multi-digit numbers need ~85 KB of text).
  Total static footprint stays ~8 MB.
- Memory is now small-and-growing: INITIAL 32 MB, grows to at most 256 MB.
  The phone only uses what the program needs; nothing is pre-allocated at 256 MB.
- The 5 extra Emscripten exports (`_initialize`, `__indirect_function_table`,
  `setThrew`, `_emscripten_stack_restore`, `emscripten_stack_get_current`)
  are toolchain boilerplate, not Khwarizmi functions. `verify_exports.js`
  checks the 22 Khwarizmi exports and ignores the rest.

## Verification after build
- `node build/verify_exports.js khwarizmi_core.wasm` - 22 exports present.
- List of 17000 sequential numbers executes end to end.
- KH-512 test vector from `canonical/kh512.kh` matches.

## v0.86 correction
- v0.86 built and KH-512 was correct, but a list still stopped at 64:
  growing the descriptor count did not grow one list.
- v0.86 makes list storage dynamic: each descriptor points into one arena,
  starts with a 64-value slice, and `kh_array_reserve` allocates a bigger
  block on demand (append, merge, slice, sort/reverse, values, filter/map).
- Arena is 1048576 values (~24 MB static), initial memory 32 MB, grows to 256 MB.

KH-512 v0.4 داخل حزمة خوارزمي v0.86.
