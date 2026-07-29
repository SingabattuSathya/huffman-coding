// Tests for frequency counting and the file read/write helpers.

#include "huffman/Frequencies.h"
#include "io/FileIO.h"

#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

using namespace huff;

// Turn a string literal into a byte vector for convenience.
static std::vector<uint8_t> bytesOf(const std::string& s) {
    return std::vector<uint8_t>(s.begin(), s.end());
}

static void testCounts() {
    // The example from the README: A=5, C=6, B=1, D=3.
    FrequencyTable freq = countFrequencies(bytesOf("BCAADDDCCACACAC"));
    assert(freq['A'] == 5);
    assert(freq['B'] == 1);
    assert(freq['C'] == 6);
    assert(freq['D'] == 3);
    assert(freq['Z'] == 0);   // a byte that never appears
}

static void testEmpty() {
    FrequencyTable freq = countFrequencies({});
    for (uint64_t count : freq) {
        assert(count == 0);
    }
}

static void testFileRoundTrip() {
    // Include a zero byte to make sure binary data survives the trip.
    std::vector<uint8_t> original = {0x00, 0x11, 0xFF, 0x42, 0x00, 0x7A};
    std::string path = "test_fileio_tmp.bin";

    assert(writeFile(path, original));

    std::vector<uint8_t> loaded;
    assert(readFile(path, loaded));
    assert(loaded == original);

    std::remove(path.c_str());
}

static void testMissingFile() {
    std::vector<uint8_t> loaded;
    assert(!readFile("this_file_does_not_exist.bin", loaded));
}

int main() {
    testCounts();
    testEmpty();
    testFileRoundTrip();
    testMissingFile();
    std::puts("test_frequencies: all checks passed");
    return 0;
}
