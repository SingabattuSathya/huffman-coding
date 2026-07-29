// Tests for the tricky inputs: empty files, single-symbol files, and data that
// doesn't compress. All must round-trip, and the output must never be much
// larger than the original thanks to the stored-raw fallback.

#include "Decoder.h"
#include "Encoder.h"
#include "format/Format.h"
#include "io/FileIO.h"

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using namespace huff;

// The small header used by stored-raw files: magic + flags + size.
static const size_t RAW_HEADER = MAGIC_SIZE + 1 + 8;

// Round-trip the input and return the size of the compressed file.
static size_t roundTripAndMeasure(const std::vector<uint8_t>& input) {
    std::string inPath = "test_edge_in.tmp";
    std::string huffPath = "test_edge.huff";
    std::string outPath = "test_edge_out.tmp";

    assert(writeFile(inPath, input));
    assert(compress(inPath, huffPath));
    assert(decompress(huffPath, outPath));

    std::vector<uint8_t> restored;
    assert(readFile(outPath, restored));
    assert(restored == input);

    std::vector<uint8_t> compressed;
    assert(readFile(huffPath, compressed));

    std::remove(inPath.c_str());
    std::remove(huffPath.c_str());
    std::remove(outPath.c_str());
    return compressed.size();
}

static void testEmpty() {
    // An empty file must round-trip and stay tiny (just the small raw header).
    size_t size = roundTripAndMeasure({});
    assert(size <= RAW_HEADER);
}

static void testSingleSymbol() {
    std::vector<uint8_t> input(50, 'a');
    roundTripAndMeasure(input);   // correctness is enough here
}

static void testIncompressibleStaysSmall() {
    // Data with all 256 byte values used evenly barely compresses, so the raw
    // fallback should kick in and keep us at original + small header.
    std::vector<uint8_t> input;
    for (int rep = 0; rep < 8; rep++) {
        for (int b = 0; b < 256; b++) {
            input.push_back(static_cast<uint8_t>(b));
        }
    }
    size_t size = roundTripAndMeasure(input);
    assert(size <= input.size() + RAW_HEADER);
}

static void testStoredRawFlagIsUsed() {
    // Truly random-looking data (a pseudo-random sequence) should be stored raw.
    std::vector<uint8_t> input;
    uint32_t x = 12345;
    for (int i = 0; i < 4000; i++) {
        x = x * 1103515245u + 12345u;   // simple LCG, no real randomness needed
        input.push_back(static_cast<uint8_t>(x >> 16));
    }

    std::string inPath = "test_edge_raw_in.tmp";
    std::string huffPath = "test_edge_raw.huff";
    assert(writeFile(inPath, input));
    assert(compress(inPath, huffPath));

    std::vector<uint8_t> compressed;
    assert(readFile(huffPath, compressed));
    assert((compressed[MAGIC_SIZE] & FLAG_STORED_RAW) != 0);   // raw flag set
    assert(compressed.size() <= input.size() + RAW_HEADER);

    std::remove(inPath.c_str());
    std::remove(huffPath.c_str());
}

int main() {
    testEmpty();
    testSingleSymbol();
    testIncompressibleStaysSmall();
    testStoredRawFlagIsUsed();
    std::puts("test_edgecases: all checks passed");
    return 0;
}
