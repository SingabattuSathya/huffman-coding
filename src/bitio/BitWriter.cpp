#include "bitio/BitWriter.h"

namespace huff {

void BitWriter::writeBit(int bit) {
    current = (current << 1) | (bit & 1);
    used++;
    bits++;

    if (used == 8) {
        out.push_back(current);
        current = 0;
        used = 0;
    }
}

void BitWriter::writeBits(uint64_t value, int count) {
    for (int i = count - 1; i >= 0; i--) {
        writeBit((value >> i) & 1);
    }
}

void BitWriter::flush() {
    if (used == 0) {
        return;
    }
    current <<= (8 - used);   // left-align the leftover bits
    out.push_back(current);
    current = 0;
    used = 0;
}

}  // namespace huff
