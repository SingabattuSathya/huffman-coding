# Mini-Gzip: A Huffman-Based File Compressor in C++

> A from-scratch file compression tool that combines **LZ77** and **Canonical Huffman coding** — the same two ideas that power `gzip`, `zip`, and `PNG`.
>
> This README is written to be **extremely beginner-friendly**. If you have never heard of compression before, start at the top and read straight through. Every idea is explained with small, worked examples before any code appears.
>
> 🌿 **You are on the `LZ77` branch — the full "mini-gzip" (Huffman + LZ77).** If you're new to compression and want to understand Huffman coding on its own *first*, start on the **`main`** branch (`git checkout main`), which implements pure Huffman with no LZ77. This branch adds LZ77 on top for significantly better compression.

---

## Table of Contents

1. [What Is This Project?](#1-what-is-this-project)
2. [What Is Data Compression? (The Big Picture)](#2-what-is-data-compression-the-big-picture)
3. [How Computers Store Data: Bits and Bytes](#3-how-computers-store-data-bits-and-bytes)
4. [Part A — Huffman Coding (The Heart of the Project)](#4-part-a--huffman-coding-the-heart-of-the-project)
   - [4.1 The Core Idea](#41-the-core-idea)
   - [4.2 Step 1: Count the Frequencies](#42-step-1-count-the-frequencies)
   - [4.3 Step 2: Build the Huffman Tree](#43-step-2-build-the-huffman-tree)
   - [4.4 Step 3: Read the Codes off the Tree](#44-step-3-read-the-codes-off-the-tree)
   - [4.5 Step 4: Encode the Message](#45-step-4-encode-the-message)
   - [4.6 Step 5: Decode the Message](#46-step-5-decode-the-message)
   - [4.7 Why Huffman Codes Are Never Ambiguous](#47-why-huffman-codes-are-never-ambiguous)
5. [Canonical Huffman Codes (The Smart Way to Store the Tree)](#5-canonical-huffman-codes-the-smart-way-to-store-the-tree)
6. [Part B — LZ77 (Finding Repeated Text)](#6-part-b--lz77-finding-repeated-text)
7. [Putting It Together: The Mini-Gzip Pipeline](#7-putting-it-together-the-mini-gzip-pipeline)
8. [Bit-Level I/O: The Part Beginners Get Wrong](#8-bit-level-io-the-part-beginners-get-wrong)
9. [The File Format](#9-the-file-format)
10. [Sharing & Transmitting Compressed Files](#10-sharing--transmitting-compressed-files)
11. [Handling the Tricky Edge Cases](#11-handling-the-tricky-edge-cases)
12. [Project Structure](#12-project-structure)
13. [How to Build and Run](#13-how-to-build-and-run)
14. [Testing and Benchmarks](#14-testing-and-benchmarks)
15. [Glossary](#15-glossary)

---

## 1. What Is This Project?

This project is a **command-line program** — let's call it `mgz` — that can do two things:

- **Compress** a file: make it smaller so it takes less space on disk.
- **Decompress** a file: turn the smaller file back into an *exact*, byte-for-byte copy of the original.

```
$ mgz compress   report.txt   report.mgz     # 1.0 MB  →  380 KB
$ mgz decompress report.mgz    restored.txt   # 380 KB  →  1.0 MB (identical to report.txt)
```

The golden rule of a compressor is **lossless round-tripping**:

> `decompress(compress(x))` must always equal `x` — every single byte, for *any* file (text, images, PDFs, executables — anything).

We achieve this by combining two famous techniques:

| Stage | Name | Job |
|-------|------|-----|
| 1 | **LZ77** | Find repeated chunks of data and replace them with short "copy from earlier" instructions. |
| 2 | **Huffman coding** | Take whatever LZ77 produced and represent frequent things with fewer bits. |

This is *exactly* the recipe used by real-world `gzip`. Hence the name **mini-gzip**.

> **New to compression?** Don't worry about LZ77 yet. Huffman coding (Part A) is the heart of the project and is fully understandable on its own. Read that first; LZ77 is a bonus layer on top.

---

## 2. What Is Data Compression? (The Big Picture)

Imagine you want to text a friend this sentence:

```
aaaaaaaaaaaaaaaaaaaa
```

That's the letter `a` twenty times. Instead of typing 20 characters, you could write:

```
20a
```

Your friend reads "20a" and mentally expands it back to twenty `a`s. You sent **3 characters instead of 20** — and no information was lost. That is compression in a nutshell:

> **Compression = describing the same information using fewer symbols by taking advantage of patterns.**

Two kinds of patterns matter for us:

1. **Some symbols appear more often than others.** In English text, `e` and `space` are extremely common; `q` and `z` are rare. If common symbols get *short* codes and rare symbols get *long* codes, the total shrinks. → This is what **Huffman coding** exploits.

2. **Some sequences repeat.** In `"the cat sat on the mat"`, the word `"the "` appears twice, and `"at"` appears three times. If we can say *"copy that bit from earlier"* instead of repeating it, we save space. → This is what **LZ77** exploits.

**Lossless vs. lossy:** Our compressor is **lossless** — you get back *exactly* what you put in. (JPEG and MP3 are *lossy* — they throw away detail you won't notice to save more space. We never do that.)

---

## 3. How Computers Store Data: Bits and Bytes

To understand compression you must understand how data is stored. This section is the foundation; take it slowly.

- A **bit** is the smallest unit of data: it is either `0` or `1`.
- A **byte** is a group of **8 bits**. Example: `01000001`.
- One byte can represent **256 different values** (from `0` to `255`), because 8 bits give 2⁸ = 256 combinations.

Every file on your computer — text, image, video — is ultimately just a long sequence of bytes.

**Text example.** Characters are stored using a table called ASCII, which maps each character to a number (a byte):

| Character | ASCII number | As 8 bits (binary) |
|-----------|-------------|--------------------|
| `A` | 65 | `01000001` |
| `B` | 66 | `01000010` |
| `a` | 97 | `01100001` |
| ` ` (space) | 32 | `00100000` |

So the 3-character text `"Aa "` is stored as:

```
01000001 01100001 00100000    ← 3 bytes = 24 bits
```

**Key insight that motivates Huffman:** normally *every* character uses the **same 8 bits**, no matter how common or rare it is. That's wasteful! If `A` shows up a thousand times, we're spending 8 bits on it every single time. Huffman coding fixes exactly this: give common characters *short* bit-codes and rare characters *long* ones.

---

## 4. Part A — Huffman Coding (The Heart of the Project)

### 4.1 The Core Idea

> **Give frequently-used symbols short bit-codes, and rarely-used symbols long bit-codes.**

Normally every character is 8 bits. Huffman lets `e` be maybe 3 bits and `z` be 10 bits. Because `e` appears *so much more often* than `z`, the total number of bits goes way down.

We'll walk through a complete example. Suppose we want to compress this short message:

```
BCAADDDCCACACAC
```

That's **15 characters**. Stored normally at 8 bits each, that's **15 × 8 = 120 bits**. Let's beat that.

### 4.2 Step 1: Count the Frequencies

First, count how many times each character appears:

| Character | Count |
|-----------|-------|
| `A` | 5 |
| `C` | 6 |
| `B` | 1 |
| `D` | 3 |

(Check: 5 + 6 + 1 + 3 = 15 ✓)

**In code**, this is just an array of 256 counters (one slot per possible byte value):

```cpp
std::array<uint64_t, 256> freq{};        // all zeros to start
for (unsigned char byte : data) {
    freq[byte]++;                          // bump the counter for this byte
}
```

We use 256 slots so this works for *any* file, not just text — every possible byte value gets a counter.

### 4.3 Step 2: Build the Huffman Tree

This is the clever part. We build a **binary tree** (a structure where each node has up to two children) using this rule:

> **Repeatedly take the two lowest-frequency items and merge them into one new node whose frequency is their sum. Keep going until only one node is left.**

To always grab the two smallest, we use a **min-heap** (a "priority queue" that always hands you the smallest item first). In C++ that's `std::priority_queue`.

Let's do it by hand. We start with one "leaf" node per character:

```
A:5    C:6    B:1    D:3
```

**Merge 1** — the two smallest are `B:1` and `D:3`. Merge them into a node of frequency `1 + 3 = 4`:

```
        (4)
       /   \
     B:1   D:3

Remaining pool:  A:5   C:6   (4)
```

**Merge 2** — the two smallest are now `(4)` and `A:5`. Merge them into `4 + 5 = 9`:

```
          (9)
        /    \
      (4)    A:5
     /   \
   B:1   D:3

Remaining pool:  C:6   (9)
```

**Merge 3** — only two items left: `C:6` and `(9)`. Merge into `6 + 9 = 15`:

```
              (15)  ← ROOT
             /    \
          C:6     (9)
                 /   \
               (4)   A:5
              /   \
            B:1   D:3
```

Only one node remains — the **root**. The tree is done. Notice how the tree *naturally* pushed the rare `B` and `D` deep down (long codes) and kept common `C` near the top (short code). That's the magic happening automatically.

**In code**, each merge looks like this:

```cpp
struct Node {
    uint64_t freq;
    int symbol;                 // the byte value, or -1 for an internal (merged) node
    std::unique_ptr<Node> left, right;
};

// A min-heap that always returns the node with the SMALLEST frequency first:
auto cmp = [](const Node* a, const Node* b) { return a->freq > b->freq; };
std::priority_queue<Node*, std::vector<Node*>, decltype(cmp)> pq(cmp);

// ... push one leaf node per character that appears ...

while (pq.size() > 1) {
    Node* a = pq.top(); pq.pop();          // smallest
    Node* b = pq.top(); pq.pop();          // second smallest
    auto parent = new Node{a->freq + b->freq, -1, ...};  // merge
    parent->left  = a;
    parent->right = b;
    pq.push(parent);
}
Node* root = pq.top();                       // the last node standing
```

### 4.4 Step 3: Read the Codes off the Tree

Now we assign a **bit-code** to each character by walking from the root down to it. The rule:

> **Every time you go LEFT, write a `0`. Every time you go RIGHT, write a `1`.**

Walk down to each leaf and record the path:

- `C`: root → left → **`0`**
- `A`: root → right → right → **`11`**
- `B`: root → right → left → left → **`100`**
- `D`: root → right → left → right → **`101`**

So our **code table** is:

| Character | Count | Code | Code length |
|-----------|-------|------|-------------|
| `C` | 6 | `0` | 1 bit |
| `A` | 5 | `11` | 2 bits |
| `B` | 1 | `100` | 3 bits |
| `D` | 3 | `101` | 3 bits |

See how it worked out? The most common character (`C`, 6 times) got the shortest code (1 bit). The rarest (`B`, once) got a long code (3 bits). That's the whole point.

**In code**, we walk the tree with a recursive function (DFS), building up the path as we go:

```cpp
void assignCodes(Node* node, std::string path, std::array<std::string,256>& table) {
    if (!node) return;
    if (node->symbol != -1) {                 // it's a leaf → store its code
        table[node->symbol] = path.empty() ? "0" : path;  // (single-symbol edge case → "0")
        return;
    }
    assignCodes(node->left,  path + "0", table);   // go left  → append 0
    assignCodes(node->right, path + "1", table);   // go right → append 1
}
```

> ⚠️ In the *real* project we don't store codes as text strings like `"100"` (that would be huge). We store them as actual bits. Strings are used **here only to make the explanation clear**. See [Section 8](#8-bit-level-io-the-part-beginners-get-wrong).

### 4.5 Step 4: Encode the Message

Now replace each character in the original message with its code and concatenate:

```
Original:  B    C   A    A    D    D    D    C   C   A    C   A    C   A    C
Codes:     100  0   11   11   101  101  101  0   0   11   0   11   0   11   0
```

Glue them together into one long bitstream:

```
100 0 11 11 101 101 101 0 0 11 0 11 0 11 0
= 100011111011011010011011011 0
```

Let's count the bits:

- `B`: 1 × 3 = 3 bits
- `C`: 6 × 1 = 6 bits
- `A`: 5 × 2 = 10 bits
- `D`: 3 × 3 = 9 bits
- **Total = 28 bits**

Compare to the original **120 bits** (15 chars × 8 bits). We shrank it to **28 bits** — under a quarter of the size! 🎉

*(In a real file we'd also store the tree so the decoder can rebuild it — for tiny messages that overhead matters, but for real files it's negligible.)*

### 4.6 Step 5: Decode the Message

Decoding is beautifully simple. Walk the bitstream one bit at a time, moving through the tree:

> **Start at the root. For each bit: `0` → go left, `1` → go right. When you land on a leaf, output that character and jump back to the root.**

Let's decode the start of our stream `100011...`:

| Bits read | Movement | At a leaf? | Output |
|-----------|----------|-----------|--------|
| `1` | root → right | no | |
| `0` | → left | no | |
| `0` | → left | **yes → `B`** | `B` |
| `0` | root → left | **yes → `C`** | `C` |
| `1` | root → right | no | |
| `1` | → right | **yes → `A`** | `A` |

...and so on. We recover `B C A ...` exactly. No information was lost.

```cpp
Node* cur = root;
for (bit in bitstream) {
    cur = (bit == 0) ? cur->left : cur->right;   // step down
    if (cur->symbol != -1) {                     // reached a leaf
        output(cur->symbol);
        cur = root;                              // reset for the next character
    }
}
```

### 4.7 Why Huffman Codes Are Never Ambiguous

You might worry: if codes have different lengths, how does the decoder know where one code ends and the next begins? There are no spaces in the real bitstream!

The answer is the **prefix property**:

> **No code is a *prefix* (a starting portion) of any other code.**

Look at our codes: `0`, `11`, `100`, `101`. Notice that `0` never *begins* any other code. `11` never begins another. And so on. This is *guaranteed* by the tree structure: characters only ever sit at **leaves**, never at internal nodes, so no character's path can be the beginning of another character's path.

Because of this property, the decoder is never confused — the moment it reaches a leaf, it *knows* the code is complete. This is why the decode loop in 4.6 just works.

---

## 5. Canonical Huffman Codes (The Smart Way to Store the Tree)

There's a problem we glossed over: **to decode, the reader needs the same tree the encoder used.** So we must store the tree inside the compressed file. Storing the whole tree structure is bulky and wasteful.

**Canonical Huffman coding** is a brilliant trick that lets us store *only the length of each symbol's code* — not the codes themselves, not the tree.

**The insight:** if you know how *long* each symbol's code is, and you agree on a fixed rule for assigning the actual bits, then encoder and decoder will *independently* arrive at the exact same codes. You never have to transmit the codes — just the lengths.

**The rule** (simplified):

1. Sort symbols by (code length, then symbol value).
2. Assign codes as consecutive binary numbers, starting from 0.
3. Each time the code length increases, shift left (append a zero bit) to make room.

**Example.** Suppose Huffman gave us these code *lengths*:

| Symbol | Length |
|--------|--------|
| `A` | 2 |
| `B` | 3 |
| `C` | 3 |
| `D` | 2 |

Canonical assignment produces:

| Symbol | Length | Canonical code |
|--------|--------|----------------|
| `A` | 2 | `00` |
| `D` | 2 | `01` |
| `B` | 3 | `100` |
| `C` | 3 | `101` |

The codes are *different* from the tree-walk codes, but they're **just as good** (same lengths = same compression) and the decoder can regenerate them from the length list alone.

**Why this is a big deal:** instead of storing a whole tree, the header just stores a small list of code lengths (often one byte per symbol, or even less with clever packing). This is precisely what real formats like DEFLATE and JPEG do. Implementing it marks the difference between a toy project and a real one.

> **Length-limited codes (advanced).** Real formats cap the maximum code length (DEFLATE: 15 bits) so lengths fit in fixed-width fields. An algorithm called **package-merge** produces optimal codes that respect this cap. This is an impressive extra to add once the basics work.

---

## 6. Part B — LZ77 (Finding Repeated Text)

Huffman shrinks data by re-coding *individual symbols*. But it can't exploit *repeated sequences*. LZ77 handles those.

**The idea:** as we scan the data, whenever we see a chunk we've *already seen recently*, we replace it with a short instruction: *"copy N bytes starting from D bytes back."* This is called a **back-reference** `(distance, length)`.

**Example.** Consider:

```
the cat sat on the mat
```

By the time we reach the second `the `, we've already seen `the ` near the start. Instead of storing those 4 characters again, we emit a back-reference:

```
the cat sat on (copy 4 chars from 14 back) mat
                └────── distance=14, length=4 ──────┘
```

LZ77's output is therefore a stream of two kinds of tokens:

- **Literal** — a single raw byte, e.g. `'t'`, used when there's no useful earlier match.
- **Match** — a `(distance, length)` pair meaning "copy `length` bytes from `distance` bytes ago."

**Decoding LZ77** is trivial: walk the token stream, copy literals straight to the output, and for each match, copy the referenced bytes from what you've already reconstructed.

**The hard part — finding matches quickly.** Checking every earlier position for a match is O(n²) and far too slow. The professional trick (used by zlib) is a **hash chain**:

1. Hash every 3-byte sequence into a table.
2. Positions that share a hash are linked together in a chain.
3. To find a match at the current spot, hash the next 3 bytes, then walk that chain to find the longest match — instead of scanning the whole file.

Key parameters, mirroring DEFLATE:

- **Window size:** 32 KB — matches can reference up to 32,768 bytes back.
- **Max match length:** 258 bytes.
- **Min match length:** 3 bytes (shorter matches aren't worth encoding as a reference).

**Why LZ77 + Huffman together?** LZ77 turns the file into a stream of literals and matches. That stream *still* has uneven symbol frequencies (some literals and match-lengths are far more common than others). So we run Huffman on the LZ77 output to squeeze out the remaining redundancy. **LZ77 removes repetition; Huffman removes symbol-frequency waste.** Together they are `gzip`.

---

## 7. Putting It Together: The Mini-Gzip Pipeline

Here is the full journey of your data through the compressor:

```
                         COMPRESSION
   ┌─────────────┐   ┌─────────┐   ┌──────────────────┐   ┌──────────┐
   │  Original   │──▶│  LZ77   │──▶│ Canonical Huffman │──▶│  .mgz    │
   │   bytes     │   │ (find   │   │ (short codes for  │   │  file    │
   │             │   │ repeats)│   │  frequent tokens) │   │          │
   └─────────────┘   └─────────┘   └──────────────────┘   └──────────┘

                        DECOMPRESSION  (exact reverse)
   ┌──────────┐   ┌──────────────────┐   ┌─────────┐   ┌─────────────┐
   │  .mgz    │──▶│ Huffman decode   │──▶│  LZ77   │──▶│  Original   │
   │  file    │   │ (bits → tokens)  │   │ expand  │   │   bytes     │
   │          │   │                  │   │ copies  │   │ (identical) │
   └──────────┘   └──────────────────┘   └─────────┘   └─────────────┘
```

1. **Read** the input file into memory as raw bytes.
2. **LZ77:** scan for repeats, produce a stream of literals + `(distance, length)` matches.
3. **Count frequencies** of everything in that token stream.
4. **Build Huffman codes** (canonical) for the tokens.
5. **Write** a header (magic number, original size, code lengths) + the packed bitstream.
6. To **decompress:** read the header, rebuild the canonical codes, Huffman-decode back into tokens, then run LZ77 expansion to recover the original bytes.

---

## 8. Bit-Level I/O: The Part Beginners Get Wrong

This is the single most important engineering detail. **The #1 mistake beginners make is storing codes as text strings like `"100"`.**

Here's why that's a disaster. The string `"100"` is *three characters*, and each character is a byte (8 bits). So storing the code `"100"` as text takes **24 bits** — even though the code is only supposed to be **3 bits**! Your "compressed" file ends up *bigger* than the original. 💥

**The fix:** we must write *actual individual bits* and pack 8 of them into each byte.

The problem is that files are written one *byte* (8 bits) at a time — you can't write a single bit to disk. So we build a small buffer:

- **BitWriter:** collects bits one at a time in an 8-bit buffer. Once 8 bits accumulate, it writes that full byte to the file and clears the buffer.
- **BitReader:** reads a byte from the file, then hands out its bits one at a time on request.

```cpp
class BitWriter {
    std::vector<uint8_t> out;
    uint8_t  buffer = 0;    // bits waiting to be written
    int      count  = 0;    // how many bits are currently in buffer

public:
    void writeBit(int bit) {
        buffer = (buffer << 1) | (bit & 1);   // shift left, drop the new bit in at the right
        if (++count == 8) {                    // buffer full?
            out.push_back(buffer);             // flush the completed byte
            buffer = 0;
            count  = 0;
        }
    }

    void flush() {                             // call at the very end
        if (count > 0) {                       // partial byte left over?
            buffer <<= (8 - count);            // pad the remaining bits with zeros
            out.push_back(buffer);
        }
    }
};
```

**The padding problem (and its solution).** Files must be a whole number of bytes. If our bitstream is 28 bits long, that's 3 full bytes (24 bits) plus 4 leftover bits. We pad the last byte with 4 zero bits to reach 32 bits (4 bytes). But now the decoder sees 4 extra `0` bits at the end — how does it know they're padding and not real data?

**Solution:** store the **original data length** in the header. The decoder decodes exactly that many symbols and then *stops*, ignoring any leftover padding bits. Simple and bulletproof.

> **Bit order matters.** DEFLATE packs bits least-significant-bit first. For your *own* format you can choose either order — just make sure BitWriter and BitReader agree. Pick one convention and document it.

---

## 9. The File Format

A compressed `.mgz` file is not just the bitstream — it needs a **header** so the decoder can work standalone (without needing the original around). Here's a clean layout:

```
┌───────────────────────────────────────────────────────────┐
│ MAGIC NUMBER   4 bytes   "MGZ1"  — identifies the format     │
├───────────────────────────────────────────────────────────┤
│ FLAGS          1 byte    e.g. bit0 = "stored raw" fallback   │
├───────────────────────────────────────────────────────────┤
│ ORIGINAL SIZE  8 bytes   number of bytes in the original     │
│                          (tells the decoder when to stop)    │
├───────────────────────────────────────────────────────────┤
│ CODE LENGTHS   variable  the canonical Huffman code lengths  │
│                          (decoder rebuilds the codes)        │
├───────────────────────────────────────────────────────────┤
│ PACKED BITSTREAM   rest of file   the actual compressed data │
└───────────────────────────────────────────────────────────┘
```

- **Magic number:** so the tool can refuse to "decompress" a file that isn't ours (and detect corruption).
- **Flags:** small options. The most important is a *"stored raw"* flag — see the next section.
- **Original size:** solves the padding problem from Section 8.
- **Code lengths:** thanks to canonical Huffman, we store *lengths*, not the whole tree — compact.
- **Packed bitstream:** the real compressed payload.

---

## 10. Sharing & Transmitting Compressed Files

A natural question: *once I compress a file, can I only decompress it on my own computer — or can I send it to someone else and have them decompress it too?*

**The answer: you can send it to anyone, anywhere, and they can decompress it back to the exact original.** This is exactly how `gzip`, `.zip`, and every download you've ever unzipped work. But there's one crucial condition, and understanding it explains the *entire* reason the file has a header.

### The one rule that makes it work

> **The compressed file must be *self-contained* — it must carry inside it everything the decompressor needs. Nothing can be left behind on your machine.**

### The common misconception

Beginners often imagine decompression works like this — and it does **not**:

```
❌ WRONG mental model:

  Your computer                          Friend's computer
  ┌──────────────┐                       ┌──────────────┐
  │ original.txt │                       │              │
  │ huffman tree │  ── sends only bits ─▶│  ??? has no  │
  │ code lengths │                       │  idea what   │
  │              │                       │  the bits    │
  └──────────────┘                       │  mean!       │
                                         └──────────────┘
```

If you send *only the packed bits* `100011...`, the friend is helpless: they don't know that `100` = `B`, `0` = `C`, etc. That knowledge (the Huffman codes) lived only on *your* computer. The bits are meaningless without it.

### The correct picture: the file carries its own "instructions"

A proper compressed file is like **flat-pack furniture**: the box contains both the parts *and* the assembly instructions. You never have to phone the factory. Our header *is* those instructions:

```
✅ CORRECT — the .mgz file is self-contained:

  ┌─────────────────────────────────────────┐
  │            output.mgz file                │
  │                                           │
  │   HEADER  (the "instructions"):           │
  │     • magic number "MGZ1"                 │
  │     • original file size                  │
  │     • the code lengths ──┐                │
  │                          │ everything the │
  │   PAYLOAD:               │ decoder needs  │
  │     • packed bitstream ──┘ is right here  │
  └─────────────────────────────────────────┘
```

Because the header and the payload travel together *inside the one file*, whoever receives it has 100% of what they need. Your computer, your program's memory, your original file — none of it is required anymore. **The file stands alone.**

### A transfer, walked through end to end

Say you compress `report.txt` and send it to a friend.

**Step 1 — You compress (on your computer):**

```
report.txt  ──▶  [ your mgz program ]  ──▶  report.mgz
  1.0 MB                                      380 KB
```

Your program writes into `report.mgz`: the magic number, the original size (`1,048,576`), the canonical code lengths, and the 380 KB bitstream.

**Step 2 — You transmit it.** Send `report.mgz` by **any** method — it's just an ordinary file of bytes:

- 📧 Email attachment  💬 Slack / WhatsApp  ☁️ Google Drive / Dropbox  🔗 a download link  🔌 a USB stick

The transport has no idea it's "compressed data" — to it, it's just 380 KB of bytes, as portable as a photo. Nothing about compression is "local."

**Step 3 — Your friend decompresses (on *their* computer):**

```
report.mgz  ──▶  [ mgz program ]  ──▶  report.txt
  380 KB                                 1.0 MB  (byte-for-byte identical)
```

Using *only* what's inside the file, the decompressor:

1. **Reads the magic number** `"MGZ1"` → confirms it understands the format (and rejects unrelated/corrupt files).
2. **Reads the original size** → knows to output exactly that many bytes, then stop (this is how it ignores the padding bits from [Section 8](#8-bit-level-io-the-part-beginners-get-wrong)).
3. **Reads the code lengths** → regenerates the *exact same* canonical Huffman codes you used. This is the payoff of canonical Huffman: the friend rebuilds identical codes from the lengths alone — you never had to send the tree itself.
4. **Reads the bitstream** and decodes it bit by bit into bytes.
5. **(With LZ77)** expands any `(distance, length)` back-references by copying earlier bytes.

Out comes a perfect copy of the original. ✓

### What the other person actually needs

| They need... | They do **not** need... |
|---|---|
| A program that understands the format (your `mgz` tool, or a compatible one) | Your original file |
| | Your computer or your program's memory |
| | Your Huffman tree (it's rebuilt from the lengths in the header) |
| | To be online or connected to you |

That's it. Hand them the `.mgz` file and the decompressor, and they are fully independent — exactly like downloading a `.zip` from a website whose server compressed it long ago and has no further involvement.

### An analogy to make it stick

Compression is like a **secret code with a decoder key**:

- Send the coded message but keep the key at home → the recipient is stuck. *(The beginner mistake: sending only the bitstream.)*
- Tuck a copy of the key **inside the envelope** → anyone who opens it can decode the message. *(This is the header — it rides along inside every compressed file.)*

### Two important practical notes

**1. Compatibility.** Your `.mgz` files can be decompressed by *your* program on any operating system (Windows, Mac, Linux — bytes are bytes). They are **not** decompressable by standard `gzip`, because `.mgz` is your own custom format. Making real `gunzip` open your files would require emitting a spec-exact DEFLATE + gzip header — the "real gzip compatibility" stretch goal. For learning and portfolio purposes, your own format is perfect and much easier to debug.

**2. Compression is not encryption.** The header makes the file *readable by anyone who has the tool* — it does **not** make it *secret*. Compression saves space; it does not protect privacy. If the data must be private in transit, compress **and then** encrypt — and always in that order, because encrypted data looks random and won't compress afterward.

> **In one sentence:** because every compressed file carries its own header (code lengths + original size), it is completely self-contained and portable — you can send it to anyone, anywhere, by any means, and their copy of the tool rebuilds your original exactly, with no help from you or your computer.

---

## 11. Handling the Tricky Edge Cases

A "very good" project handles the cases where naive ones crash. These are the classics:

**1. The empty file (0 bytes).**
There are no symbols to build a tree from. Handle it explicitly: write a header with `ORIGINAL SIZE = 0` and no bitstream. On decompress, produce an empty file. Don't let it divide-by-zero or crash.

**2. A file with only one unique byte** (e.g. `aaaaaaaa`).
The Huffman tree is a single node — there's no left/right to assign `0`/`1`, so the code would be "empty" (0 bits), which is meaningless. **Special-case it:** assign that lone symbol a 1-bit code (like `0`), and rely on the stored original size to know how many to emit.

**3. A file that gets *bigger* when compressed.**
Already-compressed data (a `.jpg`, `.zip`, or random bytes) has no exploitable patterns. Huffman + LZ77 can't shrink it — and the header overhead makes the result *larger*. **Solution:** after compressing, compare sizes. If the "compressed" version is bigger, throw it away and instead store the file **raw**, setting the *"stored raw"* flag in the header. On decompress, that flag tells the decoder to just copy the bytes out. This guarantees you *never* make a file bigger than `original + tiny header`.

**4. Very large files** (bigger than RAM).
Process the file in **blocks/chunks** rather than loading it all at once. Each block is compressed independently and is self-describing. (This also opens the door to compressing blocks in parallel with multiple threads — an impressive performance extension.)

---

## 12. Project Structure

```
mini-gzip/
├── src/
│   ├── main.cpp                     # CLI: parse args, dispatch compress/decompress
│   ├── lz77/
│   │   ├── HashChain.{h,cpp}        # fast match finder (hash chains)
│   │   └── Lz77.{h,cpp}             # produce the literal/match token stream
│   ├── huffman/
│   │   ├── CanonicalHuffman.{h,cpp} # code lengths → canonical codes
│   │   └── PackageMerge.{h,cpp}     # (advanced) length-limited codes
│   ├── bitio/
│   │   ├── BitWriter.{h,cpp}        # pack bits → bytes
│   │   └── BitReader.{h,cpp}        # unpack bytes → bits
│   ├── Encoder.{h,cpp}              # orchestrates compression
│   └── Decoder.{h,cpp}              # orchestrates decompression
├── tests/                           # unit + round-trip + fuzz tests
├── benchmarks/                      # ratio & speed vs gzip
├── CMakeLists.txt                   # build configuration
└── README.md
```

**Recommended build order** (always keep it round-tripping at each step):

1. `BitWriter` / `BitReader` — test them in isolation first.
2. Static Huffman (no LZ77) — get a real file compressing & decompressing. **First milestone: a working compressor.**
3. Canonical Huffman — store lengths instead of the whole tree.
4. LZ77 with simple (slow) match finding — feed its output into your Huffman coder. **Milestone: big compression gains.**
5. Hash-chain match finder — the speed upgrade.
6. Edge cases, then tests & benchmarks.

---

## 13. How to Build and Run

This project uses **CMake** (a standard C++ build tool) and requires a **C++17** compiler.

```bash
# 1. Configure the build (creates a 'build' folder)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# 2. Compile
cmake --build build

# 3. Run it
./build/mgz compress   input.txt   output.mgz
./build/mgz decompress output.mgz  restored.txt

# 4. Verify the round-trip is perfect (should print nothing = identical)
diff input.txt restored.txt && echo "Round-trip OK ✓"
```

Suggested CLI:

```
mgz compress   <input> <output>     Compress <input> into <output>
mgz decompress <input> <output>     Decompress <input> into <output>
mgz --help                          Show usage
```

---

## 14. Testing and Benchmarks

**Correctness is everything** in a compressor. A single wrong bit corrupts the whole file. Test aggressively:

- **Round-trip tests:** for many inputs, assert `decompress(compress(x)) == x`.
- **Property-based / random tests:** generate thousands of *random* byte buffers of random sizes and round-trip each. This is the single most effective test — it catches bugs you'd never think to write by hand.
- **Edge-case tests:** empty file, single-byte file, single-unique-byte file, already-compressed file, a huge file.
- **Fuzzing (advanced):** feed the *decoder* random/corrupt bytes and confirm it never crashes — it should reject bad input gracefully.

**Benchmarks** turn a project into a portfolio piece. Measure on a standard corpus (e.g. the **Canterbury** or **Silesia** corpus) and report:

| File | Original | mini-gzip | Ratio | gzip | Notes |
|------|----------|-----------|-------|------|-------|
| `alice.txt` | 152 KB | 61 KB | 2.49× | 54 KB | text compresses well |
| `image.bmp` | 1.0 MB | 780 KB | 1.28× | 760 KB | |
| `random.bin` | 500 KB | 500 KB | 1.00× | 500 KB | stored raw (incompressible) |

You won't *beat* `gzip` (it's decades of tuning), but landing within ~10–20% shows you understand the real thing. Also report an **entropy analysis**: compare your achieved bits/symbol against the theoretical minimum (Shannon entropy) to prove you're near-optimal.

---

## 15. Glossary

| Term | Meaning |
|------|---------|
| **Bit** | Smallest unit of data: `0` or `1`. |
| **Byte** | 8 bits; can hold 256 different values (0–255). |
| **Lossless** | Compression that reproduces the original *exactly*. |
| **Frequency** | How many times a symbol appears in the data. |
| **Huffman tree** | Binary tree that assigns short codes to frequent symbols. |
| **Prefix property** | No code is the start of another code → decoding is unambiguous. |
| **Min-heap / priority queue** | Structure that always returns the smallest item first; used to build the tree. |
| **Canonical Huffman** | A scheme where only code *lengths* need storing; codes are regenerated by a fixed rule. |
| **LZ77** | Compression that replaces repeated sequences with `(distance, length)` back-references. |
| **Back-reference** | A "copy N bytes from D bytes ago" instruction. |
| **Literal** | A single raw byte in the token stream (as opposed to a match). |
| **DEFLATE** | The LZ77 + Huffman algorithm inside `gzip`, `zip`, and `PNG`. |
| **Bitstream** | A continuous sequence of bits (not aligned to byte boundaries). |
| **Padding** | Extra zero bits added to fill the final byte; ignored on decode via the stored size. |
| **Entropy** | The theoretical minimum average bits per symbol (Shannon's limit). |
| **Round-trip** | Compress then decompress; must yield the original exactly. |

---

*Happy compressing! Start with the BitWriter and static Huffman, get a real file to round-trip, and build outward from there. Every big compressor started exactly where you are now.*
