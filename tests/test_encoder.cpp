// Tests for the encoder. Full round-trip needs the decoder (next step), so here
// we check the output file's structure: magic number, header fields, and that a
// compressible input actually gets smaller.

#include "Encoder.h"
#include "format/Format.h"
#include "io/FileIO.h"

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using namespace huff;

static std::vector<uint8_t> bytesOf(const std::string& s) {
    return std::vector<uint8_t>(s.begin(), s.end());
}

static uint64_t readUint64LE(const std::vector<uint8_t>& data, size_t offset) {
    uint64_t value = 0;
    for (int i = 0; i < 8; i++) {
        value |= static_cast<uint64_t>(data[offset + i]) << (i * 8);
    }
    return value;
}

// Compress the given bytes and return the resulting .huff file contents.
static std::vector<uint8_t> compressBytes(const std::vector<uint8_t>& input) {
    std::string inPath = "test_encoder_in.tmp";
    std::string outPath = "test_encoder_out.tmp";

    assert(writeFile(inPath, input));
    assert(compress(inPath, outPath));

    std::vector<uint8_t> result;
    assert(readFile(outPath, result));

    std::remove(inPath.c_str());
    std::remove(outPath.c_str());
    return result;
}

static void testHeaderShape() {
    // Use an input large and repetitive enough that Huffman beats raw storage,
    // so we get the full Huffman header (with the 256-byte code-length table).
    std::string text;
    for (int i = 0; i < 500; i++) {
        text += "aaaabbbbcccc";
    }
    std::vector<uint8_t> input = bytesOf(text);
    std::vector<uint8_t> out = compressBytes(input);

    // Header is magic + flags + size + 256 length bytes.
    size_t headerSize = MAGIC_SIZE + 1 + 8 + NUM_SYMBOLS;
    assert(out.size() >= headerSize);

    // Magic number.
    for (int i = 0; i < MAGIC_SIZE; i++) {
        assert(out[i] == static_cast<uint8_t>(MAGIC[i]));
    }

    // This input compresses, so the Huffman path is used (not stored raw).
    assert((out[MAGIC_SIZE] & FLAG_STORED_RAW) == 0);

    // Original size field.
    assert(readUint64LE(out, MAGIC_SIZE + 1) == input.size());
}

static void testCompressesRepetitiveData() {
    // Highly repetitive text should shrink well below its original size.
    std::string text;
    for (int i = 0; i < 1000; i++) {
        text += "aaaabbbbcccc";
    }
    std::vector<uint8_t> input = bytesOf(text);
    std::vector<uint8_t> out = compressBytes(input);

    assert(out.size() < input.size());
}

static void testMissingInput() {
    assert(!compress("no_such_input_file.tmp", "whatever.tmp"));
}

int main() {
    testHeaderShape();
    testCompressesRepetitiveData();
    testMissingInput();
    std::puts("test_encoder: all checks passed");
    return 0;
}
