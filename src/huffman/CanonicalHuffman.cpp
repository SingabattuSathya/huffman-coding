#include "huffman/CanonicalHuffman.h"

#include <algorithm>

namespace huff {

using std::sort;

CanonicalCode::CanonicalCode(const CodeLengths& lengths) {
    // List every used symbol, then sort into canonical order: shorter codes
    // first, and equal lengths broken by symbol value. Assigning consecutive
    // binary numbers in this order is what makes the code "canonical".
    for (int sym = 0; sym < 256; sym++) {
        if (lengths[sym] > 0) {
            sorted.push_back(sym);
            countAt[lengths[sym]]++;
            if (lengths[sym] > maxLength) {
                maxLength = lengths[sym];
            }
        }
    }

    sort(sorted.begin(), sorted.end(), [&](int a, int b) {
        if (lengths[a] != lengths[b]) {
            return lengths[a] < lengths[b];
        }
        return a < b;
    });

    // Walk the sorted symbols, handing out codes as increasing integers. Each
    // time the length grows we shift left to make room for the extra bits.
    uint32_t code = 0;
    int prevLength = 0;
    for (size_t i = 0; i < sorted.size(); i++) {
        int sym = sorted[i];
        int len = lengths[sym];

        code <<= (len - prevLength);

        // Record where each length range starts, for decoding.
        if (len != prevLength) {
            firstCode[len] = code;
            firstIndex[len] = static_cast<int>(i);
        }

        codes[sym].bits = code;
        codes[sym].length = static_cast<uint8_t>(len);

        code++;
        prevLength = len;
    }
}

int CanonicalCode::decodeSymbol(BitReader& reader) const {
    // Read bits one at a time, growing a candidate code, until it falls within
    // the range of codes that have the current length.
    uint32_t code = 0;
    for (int len = 1; len <= maxLength; len++) {
        int bit = reader.readBit();
        if (bit < 0) {
            return -1;   // stream ended mid-code
        }
        code = (code << 1) | bit;

        if (countAt[len] > 0) {
            uint32_t offset = code - firstCode[len];
            if (offset < static_cast<uint32_t>(countAt[len])) {
                return sorted[firstIndex[len] + offset];
            }
        }
    }
    return -1;   // no matching code (should not happen for valid input)
}

}  // namespace huff
