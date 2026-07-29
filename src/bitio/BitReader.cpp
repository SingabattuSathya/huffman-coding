#include "bitio/BitReader.h"

namespace huff {

int BitReader::readBit() {
    if (bytePos >= data.size()) {
        return -1;
    }

    // Pull out the bit at position bitPos, counting from the top of the byte.
    int shift = 7 - bitPos;
    int bit = (data[bytePos] >> shift) & 1;

    // Advance to the next bit, rolling over to the next byte when needed.
    bitPos++;
    if (bitPos == 8) {
        bitPos = 0;
        bytePos++;
    }
    return bit;
}

uint64_t BitReader::readBits(int count) {
    uint64_t value = 0;
    for (int i = 0; i < count; i++) {
        // Shift what we have left and drop the new bit in at the bottom.
        value = (value << 1) | (readBit() & 1);
    }
    return value;
}

bool BitReader::eof() const {
    return bytePos >= data.size();
}

}  // namespace huff
