#pragma once

#include <cstdint>
#include <vector>

namespace huff {

using std::vector;

// Reads bits out of a byte buffer in the same order BitWriter wrote them:
// most significant bit first (bit 7 of a byte comes out before bit 6).
class BitReader {
public:
    explicit BitReader(const vector<uint8_t>& data) : data(data) {}

    // Returns the next bit (0 or 1), or -1 once the buffer is used up.
    int readBit();

    // Reads `count` bits MSB first and returns them packed into an integer.
    uint64_t readBits(int count);

    // True when there are no more bits left to read.
    bool eof() const;

private:
    const vector<uint8_t>& data;
    size_t bytePos = 0;   // index of the byte we're currently reading from
    int bitPos = 0;       // next bit within that byte, counted from the MSB (0..7)
};

}  // namespace huff
