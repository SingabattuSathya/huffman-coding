// The most important test: compress then decompress must return the exact
// original bytes. Also checks that malformed input is rejected cleanly.

#include "Decoder.h"
#include "Encoder.h"
#include "io/FileIO.h"

#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

using namespace huff;

static std::vector<uint8_t> bytesOf(const std::string& s) {
    return std::vector<uint8_t>(s.begin(), s.end());
}

// Compress `input`, decompress the result, and confirm we get `input` back.
static void roundTrip(const std::vector<uint8_t>& input) {
    std::string inPath = "test_rt_in.tmp";
    std::string huffPath = "test_rt.huff";
    std::string outPath = "test_rt_out.tmp";

    assert(writeFile(inPath, input));
    assert(compress(inPath, huffPath));
    assert(decompress(huffPath, outPath));

    std::vector<uint8_t> restored;
    assert(readFile(outPath, restored));
    assert(restored == input);

    std::remove(inPath.c_str());
    std::remove(huffPath.c_str());
    std::remove(outPath.c_str());
}

static void testTypicalData() {
    roundTrip(bytesOf("BCAADDDCCACACAC"));
    roundTrip(bytesOf("the quick brown fox jumps over the lazy dog"));
    roundTrip(bytesOf("aaaaaaaaaaaaaaaaaaaa"));   // single repeated symbol
    roundTrip(bytesOf("ab"));                      // two symbols
}

static void testBinaryData() {
    // Every possible byte value, so nothing is special-cased away.
    std::vector<uint8_t> all;
    for (int i = 0; i < 256; i++) {
        all.push_back(static_cast<uint8_t>(i));
    }
    roundTrip(all);

    // A longer buffer with a repeating binary pattern.
    std::vector<uint8_t> pattern;
    for (int i = 0; i < 5000; i++) {
        pattern.push_back(static_cast<uint8_t>((i * 37) & 0xFF));
    }
    roundTrip(pattern);
}

static void testRejectsBadInput() {
    std::string badPath = "test_rt_bad.tmp";
    std::string outPath = "test_rt_bad_out.tmp";

    // Not a .huff file at all.
    assert(writeFile(badPath, bytesOf("this is not a huff file")));
    assert(!decompress(badPath, outPath));

    // Correct magic but truncated before the header ends.
    std::vector<uint8_t> truncated = {'H', 'U', 'F', '1', 0x00, 0x01, 0x02};
    assert(writeFile(badPath, truncated));
    assert(!decompress(badPath, outPath));

    std::remove(badPath.c_str());
    std::remove(outPath.c_str());
}

int main() {
    testTypicalData();
    testBinaryData();
    testRejectsBadInput();
    std::puts("test_roundtrip: all checks passed");
    return 0;
}
