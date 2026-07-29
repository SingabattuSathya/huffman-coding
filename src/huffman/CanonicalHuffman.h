#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "bitio/BitReader.h"
#include "huffman/HuffmanTree.h"

namespace huff {

using std::array;
using std::vector;

// The canonical code assigned to a single symbol.
struct Code {
    uint32_t bits = 0;   // the code value, right-aligned
    uint8_t length = 0;  // number of bits (0 means the symbol is unused)
};

// Given the code length of every symbol, this rebuilds the canonical Huffman
// codes deterministically. Both the encoder and decoder call this with the same
// lengths, so they end up with identical codes without ever sharing the codes
// themselves.
class CanonicalCode {
public:
    explicit CanonicalCode(const CodeLengths& lengths);

    // Look up the code for a symbol (used when encoding).
    const Code& codeFor(int symbol) const { return codes[symbol]; }

    // Read one symbol from the bit stream (used when decoding). Returns the
    // symbol value, or -1 if the bits ran out before a full code was matched.
    int decodeSymbol(BitReader& reader) const;

private:
    array<Code, 256> codes{};

    // Decoding tables, indexed by code length (1..maxLength):
    //   firstCode[len]   - the first canonical code value of that length
    //   firstIndex[len]  - offset into `sorted` for the first symbol of that length
    //   countAt[len]     - how many symbols have a code of that length
    // `sorted` lists the symbols in canonical order (by length, then value).
    array<uint32_t, 33> firstCode{};
    array<int, 33> firstIndex{};
    array<int, 33> countAt{};
    vector<int> sorted;
    int maxLength = 0;
};

}  // namespace huff
