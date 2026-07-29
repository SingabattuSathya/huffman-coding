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

}  // namespace

bool compress(const string& inPath, const string& outPath) {
    vector<uint8_t> data;
    if (!readFile(inPath, data)) {
        return false;
    }

    CodeLengths lengths = buildCodeLengths(countFrequencies(data));
    CanonicalCode code(lengths);

    // Pack the input into a bitstream using each byte's canonical code.
    BitWriter writer;
    for (uint8_t byte : data) {
        const Code& c = code.codeFor(byte);
        writer.writeBits(c.bits, c.length);
    }
    writer.flush();

    // Assemble the output: header first, then the packed bits.
    vector<uint8_t> out;
    out.insert(out.end(), MAGIC, MAGIC + MAGIC_SIZE);
    out.push_back(0);                          // flags (stored-raw comes later)
    appendUint64(out, data.size());
    out.insert(out.end(), lengths.begin(), lengths.end());
    out.insert(out.end(), writer.bytes().begin(), writer.bytes().end());

    return writeFile(outPath, out);
}

}  // namespace huff
