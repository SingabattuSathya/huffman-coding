#include "Decoder.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "bitio/BitReader.h"
#include "format/Format.h"
#include "huffman/CanonicalHuffman.h"
#include "huffman/HuffmanTree.h"
#include "io/FileIO.h"

namespace huff {

using std::vector;

namespace {

// Read a little-endian 64-bit value starting at the given offset.
uint64_t readUint64(const vector<uint8_t>& data, size_t offset) {
    uint64_t value = 0;
    for (int i = 0; i < 8; i++) {
        value |= static_cast<uint64_t>(data[offset + i]) << (i * 8);
    }
    return value;
}

}  // namespace

bool decompress(const string& inPath, const string& outPath) {
    vector<uint8_t> data;
    if (!readFile(inPath, data)) {
        return false;
    }

    // The header is magic + flags + size + one length byte per symbol.
    size_t headerSize = MAGIC_SIZE + 1 + 8 + NUM_SYMBOLS;
    if (data.size() < headerSize) {
        return false;   // too short to even hold a header
    }

    if (std::memcmp(data.data(), MAGIC, MAGIC_SIZE) != 0) {
        return false;   // not one of our files
    }

    size_t pos = MAGIC_SIZE;
    uint8_t flags = data[pos];
    pos += 1;
    uint64_t originalSize = readUint64(data, pos);
    pos += 8;

    // (The stored-raw flag is handled in a later step.)
    (void)flags;

    // Read the code lengths and rebuild the same canonical codes the encoder used.
    CodeLengths lengths{};
    for (int i = 0; i < NUM_SYMBOLS; i++) {
        lengths[i] = data[pos + i];
    }
    pos += NUM_SYMBOLS;
    CanonicalCode code(lengths);

    // Everything after the header is the packed bitstream.
    vector<uint8_t> bitstream(data.begin() + pos, data.end());
    BitReader reader(bitstream);

    // Decode exactly originalSize symbols; any trailing padding bits are ignored.
    vector<uint8_t> output;
    output.reserve(originalSize);
    for (uint64_t i = 0; i < originalSize; i++) {
        int symbol = code.decodeSymbol(reader);
        if (symbol < 0) {
            return false;   // stream ended early or was corrupt
        }
        output.push_back(static_cast<uint8_t>(symbol));
    }

    return writeFile(outPath, output);
}

}  // namespace huff
