#pragma once

#include <cstdint>

namespace huff {

// Layout of a .huff file:
//
//   MAGIC        4 bytes   "HUF1"
//   FLAGS        1 byte    bit0 = 1 means the payload is stored raw
//   ORIGINAL     8 bytes   original size in bytes, little-endian
//   CODE LENGTHS 256 bytes one length per symbol (0 = symbol unused)
//   BITSTREAM    rest      packed Huffman codes
//
// The stored-raw fallback (FLAGS bit0) is wired up in a later step; for now it
// stays zero.

constexpr char MAGIC[4] = {'H', 'U', 'F', '1'};

constexpr uint8_t FLAG_STORED_RAW = 0x01;

constexpr int MAGIC_SIZE = 4;
constexpr int NUM_SYMBOLS = 256;

}  // namespace huff
