#include "huffman/Frequencies.h"

namespace huff {

FrequencyTable countFrequencies(const std::vector<uint8_t>& data) {
    FrequencyTable freq{};   // start every count at zero
    for (uint8_t byte : data) {
        freq[byte]++;
    }
    return freq;
}

}  // namespace huff
