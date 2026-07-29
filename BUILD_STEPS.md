# Build Steps — Huffman File Compressor (main branch, no LZ77)

> **How to use this file.**
> This is a step-by-step build plan for the pure-Huffman compressor described in `Readme.md`.
> Hand Claude **one step at a time**. Say something like:
> *"Do Step 3 from BUILD_STEPS.md. Only that step — stop when its 'Done when' checks pass."*
> After you review and are happy, ask for the next step.
>
> Each step below is self-contained and lists:
> - **Goal** — what this step achieves, in one line.
> - **Files** — what to create or edit.
> - **Details** — exactly what to implement.
> - **Done when** — the checks that prove the step is finished (the "definition of done").
> - **Depends on** — which earlier steps must be complete first.
>
> **Golden rule:** the project must **compile and pass its tests after every step**. We never leave it broken between steps.

---

## Overview: the whole plan at a glance

| Step | Title | What you get |
|------|-------|--------------|
| 0 | Project skeleton & build system | An empty project that compiles and runs `huff --help`. |
| 1 | BitWriter | Pack individual bits into bytes. |
| 2 | BitReader | Read individual bits back out of bytes. |
| 3 | Bit I/O round-trip test | Proof that BitWriter + BitReader are correct. |
| 4 | Frequency counting | Count how often each byte occurs. |
| 5 | Huffman tree construction | Build the tree with a min-heap; derive code lengths. |
| 6 | Canonical code assignment | Turn code lengths into canonical codes (+ decode table). |
| 7 | Encoder (compress) | Write header + packed bitstream to a `.huff` file. |
| 8 | Decoder (decompress) | Read a `.huff` file back to the exact original. |
| 9 | CLI wiring | `huff compress` / `huff decompress` end to end. |
| 10 | Edge cases | Empty file, single-symbol file, incompressible fallback. |
| 11 | Test suite | Round-trip, property-based, and edge-case tests. |
| 12 | Benchmarks & polish | Ratio report, README touch-ups, final cleanup. |
| 13 | (Optional) Length-limited codes | Package-merge so code lengths ≤ 15 bits. |

The **first milestone** is a *working compressor* after Step 9. Steps 10–13 make it robust and portfolio-grade.

---

## Conventions used across all steps

- **Language / standard:** C++17.
- **Build system:** CMake.
- **Executable name:** `huff`.
- **Compressed file extension:** `.huff`.
- **File format** (from `Readme.md`, Section 8):
  ```
  MAGIC        4 bytes   "HUF1"
  FLAGS        1 byte    bit0 = 1 → stored raw (no Huffman)
  ORIGINAL     8 bytes   original size in bytes (little-endian uint64)
  CODE LENGTHS variable  256 entries, one byte each = code length per symbol (0 = symbol unused)
  BITSTREAM    rest      packed Huffman codes
  ```
- **Bit order:** MSB-first within each byte (first bit written goes into bit 7). Document it once and keep BitWriter/BitReader consistent.
- **No raw `new`/`delete`** where avoidable — prefer `std::vector`, `std::array`, `std::unique_ptr`.
- **Every step keeps the build green.** If a step adds a class, also add at least a trivial test or a `main` call path that exercises it.

---

## Step 0 — Project skeleton & build system

**Goal:** A project that compiles and runs `./build/huff --help`.

**Files:**
- `CMakeLists.txt`
- `src/main.cpp`
- `.gitignore` (ignore `build/`)

**Details:**
- `CMakeLists.txt`: set C++17, define an executable target `huff` from `src/main.cpp`, enable warnings (`-Wall -Wextra`).
- `src/main.cpp`: a `main()` that parses `argc/argv` just enough to recognize `--help` / `-h` and print usage:
  ```
  Usage:
    huff compress   <input> <output>
    huff decompress <input> <output>
    huff --help
  ```
  For any other args for now, print usage and exit non-zero. (Real dispatch comes in Step 9.)

**Done when:**
- `cmake -S . -B build && cmake --build build` succeeds with no warnings.
- `./build/huff --help` prints the usage text and exits 0.
- `build/` is gitignored.

**Depends on:** nothing.

---

## Step 1 — BitWriter

**Goal:** A class that accepts bits one at a time and packs them into bytes.

**Files:**
- `src/bitio/BitWriter.h`
- `src/bitio/BitWriter.cpp`
- Update `CMakeLists.txt` to include the new source.

**Details:**
- Class `BitWriter` that writes into an in-memory `std::vector<uint8_t>` (simplest; file I/O happens in the Encoder).
- API (suggested):
  - `void writeBit(int bit);`
  - `void writeBits(uint64_t value, int count);` — write the low `count` bits of `value`, MSB-first.
  - `void flush();` — pad the final partial byte with zero bits.
  - `const std::vector<uint8_t>& bytes() const;`
  - `size_t bitCount() const;` — total bits written (useful later).
- MSB-first convention: the first bit written occupies bit 7 of the first byte.

**Done when:**
- Compiles cleanly.
- A tiny inline check (temporary `main` path or a scratch test) confirms: writing bits `1,0,1` then `flush()` yields one byte `0b10100000` (`0xA0`).

**Depends on:** Step 0.

---

## Step 2 — BitReader

**Goal:** A class that reads bits back out of a byte buffer, in the same order BitWriter wrote them.

**Files:**
- `src/bitio/BitReader.h`
- `src/bitio/BitReader.cpp`
- Update `CMakeLists.txt`.

**Details:**
- Class `BitReader` constructed from a `const std::vector<uint8_t>&` (or a pointer+size / `std::span`).
- API (suggested):
  - `int readBit();` — returns 0 or 1; returns -1 (or throws) when exhausted.
  - `uint64_t readBits(int count);` — read `count` bits MSB-first into an integer.
  - `bool eof() const;`
- Must mirror BitWriter's MSB-first order exactly.

**Done when:**
- Compiles cleanly.
- Reading from the byte `0xA0` yields bits `1,0,1,0,0,0,0,0` in order.

**Depends on:** Step 1.

---

## Step 3 — Bit I/O round-trip test

**Goal:** Prove BitWriter and BitReader are inverses of each other.

**Files:**
- `tests/test_bitio.cpp` (a small test; can be a plain `assert`-based program if no framework yet, or wired into the framework chosen in Step 11 — for now a standalone test target is fine).
- Update `CMakeLists.txt` to add a test executable and register it with `add_test` / `enable_testing()`.

**Details:**
- Test: for a sequence of bit-patterns (including patterns whose length is **not** a multiple of 8), write them with BitWriter, then read them back with BitReader, and assert equality.
- Include an edge case: 0 bits, 1 bit, exactly 8 bits, 9 bits, 17 bits.
- Test `writeBits`/`readBits` with multi-bit values too.

**Done when:**
- `ctest` (or running the test binary) passes all assertions.
- Deliberately reversing a bit in the test shows it *fails* (sanity that the test actually checks something) — then revert.

**Depends on:** Steps 1, 2.

---

## Step 4 — Frequency counting

**Goal:** Count how many times each byte value (0–255) appears in the input.

**Files:**
- `src/huffman/Frequencies.h` (may be header-only)
- Optionally `src/huffman/Frequencies.cpp`
- Update `CMakeLists.txt`.

**Details:**
- Function: `std::array<uint64_t, 256> countFrequencies(const std::vector<uint8_t>& data);`
- Straightforward loop incrementing counters. Works for any bytes, not just text.
- Also add a small helper to read a whole file into `std::vector<uint8_t>` (binary mode) — put it in a `src/io/FileIO.{h,cpp}` or similar; it will be reused by the Encoder/Decoder.

**Done when:**
- Compiles.
- A quick test: `countFrequencies` of `"BCAADDDCCACACAC"` gives A=5, C=6, B=1, D=3 (matches the README example).
- File reader round-trips a small binary buffer (write bytes to a temp file, read them back, compare).

**Depends on:** Step 0.

---

## Step 5 — Huffman tree construction & code lengths

**Goal:** Build the Huffman tree from frequencies and produce the **code length** for each symbol.

**Files:**
- `src/huffman/HuffmanTree.h`
- `src/huffman/HuffmanTree.cpp`
- Update `CMakeLists.txt`.

**Details:**
- Build the tree with a `std::priority_queue` (min-heap) as described in README 4.3.
- Use `std::unique_ptr<Node>` for the tree (no raw `new`/`delete` leaks). A `Node` has: frequency, symbol (or a sentinel for internal), left, right.
- After building, walk the tree to compute the **depth (= code length)** of each symbol. Output: `std::array<uint8_t, 256> codeLengths;` (0 = symbol not present).
- **Important:** We only need code *lengths* out of this step — the actual code bits are assigned canonically in Step 6. (This keeps the design aligned with canonical Huffman and makes the header compact.)
- Handle the tie-breaking deterministically (e.g. by symbol value) so results are reproducible.

**Done when:**
- Compiles.
- Quick test on the README example (`BCAADDDCCACACAC`): the code *lengths* produced are consistent with an optimal Huffman tree (C shortest; B and D longest). Exact codes are checked in Step 6.
- No memory leaks (build with `-fsanitize=address` locally if convenient).

**Depends on:** Step 4.

---

## Step 6 — Canonical code assignment

**Goal:** Turn per-symbol code lengths into **canonical Huffman codes**, plus a structure that lets the decoder go from bits → symbol.

**Files:**
- `src/huffman/CanonicalHuffman.h`
- `src/huffman/CanonicalHuffman.cpp`
- Update `CMakeLists.txt`.

**Details:**
- Input: `std::array<uint8_t, 256> codeLengths`.
- Produce, for encoding: for each present symbol, its canonical `(code, length)` (store code in a `uint32_t`).
  - Algorithm (README Section 5): sort symbols by (length, then symbol value); assign consecutive binary numbers; shift left when the length increases.
- Produce, for decoding: a way to decode the next symbol from a BitReader. Simplest correct approach: the standard canonical-decode using `first_code[len]` / `first_symbol_index[len]` tables (DEFLATE-style). A per-length loop is fine and easy to verify.
- Function to **serialize/deserialize** the code lengths is *not* here — that lives in the file format (Steps 7/8) — but keep the canonical rebuild deterministic so encoder and decoder agree.

**Done when:**
- Compiles.
- Test: the README Section 5 example (lengths A=2,B=3,C=3,D=2) produces exactly A=`00`, D=`01`, B=`100`, C=`101`.
- Round-trip test at the code level: encode a short symbol sequence to bits via the canonical codes, then decode it back via the decode table → identical sequence.

**Depends on:** Steps 3, 5.

---

## Step 7 — Encoder (compress to `.huff`)

**Goal:** Given an input file, write a complete `.huff` file (header + bitstream).

**Files:**
- `src/Encoder.h`
- `src/Encoder.cpp`
- Update `CMakeLists.txt`.

**Details:**
- `bool compress(const std::string& inPath, const std::string& outPath);`
- Steps inside:
  1. Read input file into bytes (reuse FileIO from Step 4).
  2. Count frequencies (Step 4).
  3. Build tree → code lengths (Step 5).
  4. Assign canonical codes (Step 6).
  5. Write the header: magic `"HUF1"`, flags (0 for now), original size (uint64 little-endian), then the 256 code-length bytes.
  6. Encode each input byte to its canonical code via BitWriter; `flush()`.
  7. Write header + bitstream bytes to the output file.
- Keep the "stored raw" fallback for Step 10 — for now always Huffman-encode.

**Done when:**
- Compiles.
- Running compress on a sample text file produces a `.huff` file that is **smaller** than the original (for compressible input) and begins with the bytes `HUF1`.
- (Full correctness is proven once Step 8 exists.)

**Depends on:** Steps 4, 5, 6.

---

## Step 8 — Decoder (decompress from `.huff`)

**Goal:** Read a `.huff` file and reproduce the original bytes exactly.

**Files:**
- `src/Decoder.h`
- `src/Decoder.cpp`
- Update `CMakeLists.txt`.

**Details:**
- `bool decompress(const std::string& inPath, const std::string& outPath);`
- Steps inside:
  1. Read the file; verify magic `"HUF1"` (error out cleanly if not).
  2. Read flags and original size.
  3. Read the 256 code-length bytes; rebuild canonical codes / decode table (Step 6).
  4. Use BitReader to decode exactly `originalSize` symbols, writing each to the output.
  5. Ignore any leftover padding bits (we stop at `originalSize` — see README Section 7).
  6. Write the reconstructed bytes to the output file.
- Handle the "stored raw" flag path in Step 10.

**Done when:**
- Compiles.
- **Round-trip works:** `compress` then `decompress` a real file, and `diff` shows the restored file is byte-identical to the original.
- A truncated/garbage input is rejected with a clear error, not a crash.

**Depends on:** Steps 6, 7.

---

## Step 9 — CLI wiring

**Goal:** Wire `Encoder`/`Decoder` into the command line for real end-to-end use.

**Files:**
- `src/main.cpp` (edit)

**Details:**
- Parse subcommands:
  - `huff compress   <input> <output>` → `Encoder::compress`
  - `huff decompress <input> <output>` → `Decoder::decompress`
  - `huff --help` / `-h` → usage
- Validate argument counts; print clear errors and exit non-zero on misuse or I/O failure.
- Print a short summary line on success, e.g. `Compressed 1048576 → 612340 bytes (41.6% saved)`.

**Done when:**
- `./build/huff compress in.txt out.huff && ./build/huff decompress out.huff back.txt && diff in.txt back.txt` succeeds (no diff output).
- Bad usage prints help and returns non-zero.

**Depends on:** Steps 7, 8.

---

## Step 10 — Edge cases

**Goal:** Make the tool correct and safe on the tricky inputs (README Section 10).

**Files:**
- Edits to `Encoder.cpp`, `Decoder.cpp`, and possibly `HuffmanTree`/`CanonicalHuffman`.

**Details:**
1. **Empty file (0 bytes):** write a valid header with original size 0 and no bitstream; decompress produces an empty file. No divide-by-zero.
2. **Single unique byte** (e.g. `aaaa`): the tree is one node. Special-case so that symbol gets a 1-bit code; rely on original size to know how many to emit. Round-trips correctly.
3. **Incompressible / would-grow input:** after encoding, if the Huffman output (header + bitstream) is **larger** than the original, discard it and instead write the file **raw** with the *stored-raw* flag (bit0 of FLAGS = 1). Decompress checks that flag and copies bytes straight through. Guarantees output ≤ original + small header.

**Done when:**
- Round-trip passes for: an empty file, a single-byte file, an all-same-byte file, and an already-compressed/random file.
- For random input, the output is **not larger** than original + header (stored-raw path taken).

**Depends on:** Step 9.

---

## Step 11 — Test suite

**Goal:** A real, automated test suite that guards correctness.

**Files:**
- Pick a framework (Catch2 or GoogleTest) and integrate via CMake (`FetchContent` is convenient), OR keep lightweight assert-based test targets. State the choice in the step.
- `tests/` — organize the earlier ad-hoc tests plus new ones:
  - `test_bitio.cpp` (from Step 3)
  - `test_canonical.cpp` (from Step 6)
  - `test_roundtrip.cpp` — the important one.

**Details:**
- **Round-trip tests:** several fixed inputs (text, binary, empty, single-byte, all-same) → `decompress(compress(x)) == x`.
- **Property-based / random tests:** generate many random buffers of random sizes (including 0 and 1) and assert round-trip. Use a fixed RNG seed for reproducibility.
- **Malformed-input test:** feed the decoder corrupt/truncated data; assert it errors gracefully (no crash).
- Register all tests with `ctest`.

**Done when:**
- `ctest` runs and **all tests pass**.
- The random/property test runs at least a few hundred cases.

**Depends on:** Step 10.

---

## Step 12 — Benchmarks & polish

**Goal:** Measure compression and clean everything up for presentation.

**Files:**
- `benchmarks/` — a small script or program that compresses sample files and prints original size, compressed size, ratio, and elapsed time.
- `README.md` — fill in the real benchmark table with your measured numbers.
- General cleanup pass.

**Details:**
- Report compression ratio on a few representative files (some text, some binary, one incompressible).
- Optionally compute Shannon entropy of the input and compare achieved bits/symbol to the theoretical minimum (proves near-optimality for byte-level coding).
- Ensure `-Wall -Wextra` is clean; run ASan/UBSan once; confirm no leaks.
- Make sure the README instructions actually match the built binary.

**Done when:**
- Benchmark output exists and is reproducible.
- README benchmark table reflects real measured numbers.
- Clean build, clean tests, clean sanitizers.

**Depends on:** Step 11.

---

## Step 13 — (Optional) Length-limited codes via package-merge

**Goal:** Guarantee no code is longer than a fixed limit (e.g. 15 bits), matching real formats.

**Files:**
- `src/huffman/PackageMerge.h`
- `src/huffman/PackageMerge.cpp`
- Hook it into the code-length generation (Step 5/6 path).

**Details:**
- Implement the package-merge algorithm to produce optimal code lengths subject to a maximum length `L`.
- Replace (or make selectable) the plain tree-depth lengths with length-limited ones, then feed them into the same canonical assignment (Step 6) — no changes needed downstream.
- Add a test: no symbol ends up with a code length > `L`, and round-trip still holds.

**Done when:**
- All code lengths ≤ `L` for adversarial inputs (e.g. Fibonacci-like frequency distributions that push Huffman deep).
- Full round-trip test suite still passes.

**Depends on:** Step 6 (and ideally Step 11 for regression safety).

---

## Suggested final project layout (after all steps)

```
huffman/
├── src/
│   ├── main.cpp
│   ├── io/
│   │   └── FileIO.{h,cpp}
│   ├── bitio/
│   │   ├── BitWriter.{h,cpp}
│   │   └── BitReader.{h,cpp}
│   ├── huffman/
│   │   ├── Frequencies.{h,cpp}
│   │   ├── HuffmanTree.{h,cpp}
│   │   ├── CanonicalHuffman.{h,cpp}
│   │   └── PackageMerge.{h,cpp}     # optional (Step 13)
│   ├── Encoder.{h,cpp}
│   └── Decoder.{h,cpp}
├── tests/
│   ├── test_bitio.cpp
│   ├── test_canonical.cpp
│   └── test_roundtrip.cpp
├── benchmarks/
├── CMakeLists.txt
├── BUILD_STEPS.md
└── README.md
```

---

*Work one step at a time. After each step: build, run its "Done when" checks, review the code, then move on. The project should compile and pass tests after every single step.*
