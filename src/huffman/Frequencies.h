#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace huff {

// How often each of the 256 possible byte values appears in the data.
// Indexed by the byte value, so freq[65] is the count of 'A'.
using FrequencyTable = std::array<uint64_t, 256>;

FrequencyTable countFrequencies(const std::vector<uint8_t>& data);

}  // namespace huff
