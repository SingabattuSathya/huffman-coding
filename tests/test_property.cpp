// Property-based test: for many randomly generated buffers, compressing then
// decompressing must return the exact original. This catches bugs that hand
// written cases would never think to try. The RNG is seeded with a fixed value
// so failures are reproducible.

#include "Decoder.h"
#include "Encoder.h"
#include "io/FileIO.h"

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

using namespace huff;

// Compress then decompress and confirm the result matches the input exactly.
static bool roundTrips(const std::vector<uint8_t>& input) {
    std::string inPath = "test_prop_in.tmp";
    std::string huffPath = "test_prop.huff";
    std::string outPath = "test_prop_out.tmp";

    bool ok = writeFile(inPath, input)
              && compress(inPath, huffPath)
              && decompress(huffPath, outPath);

    std::vector<uint8_t> restored;
    ok = ok && readFile(outPath, restored) && restored == input;

    std::remove(inPath.c_str());
    std::remove(huffPath.c_str());
    std::remove(outPath.c_str());
    return ok;
}

int main() {
    std::mt19937 rng(20240521);   // fixed seed for reproducibility

    // Vary the size (including 0 and 1) and how skewed the byte distribution is.
    // A small "alphabet" makes highly compressible data; a large one makes data
    // that tends to fall back to raw storage.
    std::uniform_int_distribution<int> sizeDist(0, 4000);
    std::uniform_int_distribution<int> alphabetDist(1, 256);

    const int cases = 500;
    for (int c = 0; c < cases; c++) {
        int size = sizeDist(rng);
        int alphabet = alphabetDist(rng);
        std::uniform_int_distribution<int> byteDist(0, alphabet - 1);

        std::vector<uint8_t> input;
        input.reserve(size);
        for (int i = 0; i < size; i++) {
            input.push_back(static_cast<uint8_t>(byteDist(rng)));
        }

        if (!roundTrips(input)) {
            std::printf("FAILED on case %d (size=%d, alphabet=%d)\n",
                        c, size, alphabet);
            return 1;
        }
    }

    std::printf("test_property: all %d random cases passed\n", cases);
    return 0;
}
