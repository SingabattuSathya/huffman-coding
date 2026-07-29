#pragma once

#include <cstdint>
#include <vector>

namespace huff {

using std::vector;

// Writes bits into a byte buffer, most significant bit first.
// The first bit written becomes bit 7 of the first byte.
class BitWriter {
public:
    void writeBit(int bit);
    void writeBits(uint64_t value, int count);  // low `count` bits of value, MSB first

    // Pads the last partial byte with zeros. Does nothing if already aligned.
    void flush();

    const vector<uint8_t>& bytes() const { return out; }
    size_t bitCount() const { return bits; }

private:
    vector<uint8_t> out;
    uint8_t current = 0;   // bits collected for the byte in progress
    int used = 0;          // how many bits `current` holds (0..7)
    size_t bits = 0;       // total bits written
};

}  // namespace huff
