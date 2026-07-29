#include "Encoder.h"

#include <cstdint>
#include <vector>

#include "bitio/BitWriter.h"
#include "format/Format.h"
#include "huffman/CanonicalHuffman.h"
#include "huffman/Frequencies.h"
#include "huffman/HuffmanTree.h"
#include "io/FileIO.h"

namespace huff {

using std::vector;

namespace {

// Append a 64-bit value in little-endian order.
void appendUint64(vector<uint8_t>& out, uint64_t value) {
    for (int i = 0; i < 8; i++) {
        out.push_back(static_cast<uint8_t>(value >> (i * 8)));
    }
}

// Write the common header: magic, flags, original size.
void appendHeader(vector<uint8_t>& out, uint8_t flags, uint64_t originalSize) {
    out.insert(out.end(), MAGIC, MAGIC + MAGIC_SIZE);
    out.push_back(flags);
    appendUint64(out, originalSize);
}

// Compress with Huffman: header + code lengths + packed bitstream.
vector<uint8_t> huffmanEncode(const vector<uint8_t>& data) {
    CodeLengths lengths = buildCodeLengths(countFrequencies(data));
    CanonicalCode code(lengths);

    BitWriter writer;
    for (uint8_t byte : data) {
        const Code& c = code.codeFor(byte);
        writer.writeBits(c.bits, c.length);
    }
    writer.flush();

    vector<uint8_t> out;
    appendHeader(out, 0, data.size());
    out.insert(out.end(), lengths.begin(), lengths.end());
    out.insert(out.end(), writer.bytes().begin(), writer.bytes().end());
    return out;
}

// Store the data as-is behind a small header, for input that won't compress.
vector<uint8_t> rawStore(const vector<uint8_t>& data) {
    vector<uint8_t> out;
    appendHeader(out, FLAG_STORED_RAW, data.size());
    out.insert(out.end(), data.begin(), data.end());
    return out;
}

}  // namespace

bool compress(const string& inPath, const string& outPath) {
    vector<uint8_t> data;
    if (!readFile(inPath, data)) {
        return false;
    }

    // Try Huffman, but fall back to storing raw if that ends up larger. This
    // also covers empty and single-symbol files, which barely compress.
    vector<uint8_t> encoded = huffmanEncode(data);
    vector<uint8_t> raw = rawStore(data);
    const vector<uint8_t>& best = raw.size() < encoded.size() ? raw : encoded;

    return writeFile(outPath, best);
}

}  // namespace huff
