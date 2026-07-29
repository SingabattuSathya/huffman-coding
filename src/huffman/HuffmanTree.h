#pragma once

#include <array>
#include <cstdint>

#include "huffman/Frequencies.h"

namespace huff {

using std::array;

// The length (in bits) of each symbol's Huffman code, indexed by byte value.
// A length of 0 means the symbol does not appear in the input.
using CodeLengths = array<uint8_t, 256>;

// Builds a Huffman tree from the frequencies and returns the resulting code
// length for every symbol. We only need the lengths here; the actual code bits
// are assigned canonically in a later step.
//
// Special cases:
//   - no symbols at all  -> every length is 0
//   - exactly one symbol -> that symbol gets length 1 (a tree with one leaf has
//                           no depth otherwise, which would be meaningless)
CodeLengths buildCodeLengths(const FrequencyTable& freq);

}  // namespace huff
