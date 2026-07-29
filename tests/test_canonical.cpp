// Tests for canonical Huffman code assignment and decoding.

#include "bitio/BitReader.h"
#include "bitio/BitWriter.h"
#include "huffman/CanonicalHuffman.h"
#include "huffman/Frequencies.h"
#include "huffman/HuffmanTree.h"

#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

using namespace huff;

static std::vector<uint8_t> bytesOf(const std::string& s) {
    return std::vector<uint8_t>(s.begin(), s.end());
}

// The worked example from README section 5: lengths A=2, B=3, C=3, D=2 must
// produce codes A=00, D=01, B=100, C=101.
static void testReadmeExample() {
    CodeLengths lengths{};
    lengths['A'] = 2;
    lengths['B'] = 3;
    lengths['C'] = 3;
    lengths['D'] = 2;

    CanonicalCode code(lengths);

    assert(code.codeFor('A').length == 2 && code.codeFor('A').bits == 0b00);
    assert(code.codeFor('D').length == 2 && code.codeFor('D').bits == 0b01);
    assert(code.codeFor('B').length == 3 && code.codeFor('B').bits == 0b100);
    assert(code.codeFor('C').length == 3 && code.codeFor('C').bits == 0b101);
}

// Encode a sequence with the canonical codes, then decode it back and confirm
// we get the same symbols.
static void roundTrip(const std::string& text) {
    std::vector<uint8_t> data = bytesOf(text);
    CodeLengths lengths = buildCodeLengths(countFrequencies(data));
    CanonicalCode code(lengths);

    BitWriter writer;
    for (uint8_t byte : data) {
        const Code& c = code.codeFor(byte);
        writer.writeBits(c.bits, c.length);
    }
    writer.flush();

    BitReader reader(writer.bytes());
    for (uint8_t expected : data) {
        int decoded = code.decodeSymbol(reader);
        assert(decoded == expected);
    }
}

static void testRoundTrips() {
    roundTrip("BCAADDDCCACACAC");
    roundTrip("the quick brown fox jumps over the lazy dog");
    roundTrip("aaaaaa");             // single symbol
    roundTrip("ab");                 // two symbols
    roundTrip("abcdefghijklmnop");   // all distinct
}

int main() {
    testReadmeExample();
    testRoundTrips();
    std::puts("test_canonical: all checks passed");
    return 0;
}
