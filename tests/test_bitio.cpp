// Round-trip test for BitWriter and BitReader.
// Whatever we write with BitWriter, reading it back with BitReader must give
// the exact same bits in the same order.

#include "bitio/BitWriter.h"
#include "bitio/BitReader.h"

#include <cassert>
#include <cstdio>
#include <vector>

using huff::BitReader;
using huff::BitWriter;

// Write the given bits, flush, then read them back and check they match.
static void roundTripBits(const std::vector<int>& bits) {
    BitWriter writer;
    for (int b : bits) {
        writer.writeBit(b);
    }
    writer.flush();

    BitReader reader(writer.bytes());
    for (int expected : bits) {
        assert(reader.readBit() == expected);
    }
}

static void testBitByBit() {
    // Lengths that are not multiples of 8 exercise the padding logic.
    roundTripBits({});                          // nothing at all
    roundTripBits({1});                         // single bit
    roundTripBits({1, 0, 1});                   // partial byte
    roundTripBits({1, 1, 0, 0, 1, 0, 1, 1});    // exactly one byte
    roundTripBits({1, 0, 1, 0, 1, 0, 1, 0, 1}); // 9 bits (spills into a 2nd byte)

    std::vector<int> seventeen;
    for (int i = 0; i < 17; i++) {
        seventeen.push_back((i * 7 + 3) & 1);   // some arbitrary pattern
    }
    roundTripBits(seventeen);
}

static void testMultiBitValues() {
    // Mix values of different widths, then read them back the same way.
    BitWriter writer;
    writer.writeBits(0b101, 3);
    writer.writeBits(0xAB, 8);
    writer.writeBits(0x1F3, 12);
    writer.flush();

    BitReader reader(writer.bytes());
    assert(reader.readBits(3) == 0b101);
    assert(reader.readBits(8) == 0xAB);
    assert(reader.readBits(12) == 0x1F3);
}

int main() {
    testBitByBit();
    testMultiBitValues();
    std::puts("test_bitio: all checks passed");
    return 0;
}
