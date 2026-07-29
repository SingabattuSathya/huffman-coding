// Benchmark tool: compresses each file given on the command line and reports
// the size, compression ratio, timing, and how close we get to the theoretical
// minimum (Shannon entropy) for byte-level coding.
//
//   benchmark <file> [<file> ...]

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "Encoder.h"
#include "huffman/Frequencies.h"
#include "io/FileIO.h"

using namespace huff;
using std::string;
using std::vector;

// Shannon entropy in bits per byte: the lowest average code length any
// byte-at-a-time coder could achieve on this data.
static double entropyBitsPerByte(const vector<uint8_t>& data) {
    if (data.empty()) {
        return 0.0;
    }
    FrequencyTable freq = countFrequencies(data);
    double bits = 0.0;
    double total = static_cast<double>(data.size());
    for (uint64_t count : freq) {
        if (count > 0) {
            double p = count / total;
            bits -= p * std::log2(p);
        }
    }
    return bits;
}

static bool benchmarkFile(const string& path) {
    vector<uint8_t> data;
    if (!readFile(path, data)) {
        std::printf("  %-20s (could not read)\n", path.c_str());
        return false;
    }

    string outPath = path + ".bench.huff";

    auto start = std::chrono::steady_clock::now();
    bool ok = compress(path, outPath);
    auto end = std::chrono::steady_clock::now();
    if (!ok) {
        std::printf("  %-20s (compression failed)\n", path.c_str());
        return false;
    }

    vector<uint8_t> compressed;
    readFile(outPath, compressed);
    std::remove(outPath.c_str());

    double ms = std::chrono::duration<double, std::milli>(end - start).count();
    double ratio = data.empty() ? 1.0
                                : static_cast<double>(data.size()) / compressed.size();
    double achievedBits = data.empty()
                              ? 0.0
                              : 8.0 * compressed.size() / data.size();
    double entropy = entropyBitsPerByte(data);

    std::printf("  %-20s %9zu %9zu %7.2fx %8.2f %8.2f %8.2f ms\n",
                path.c_str(), data.size(), compressed.size(), ratio,
                entropy, achievedBits, ms);
    return true;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::printf("Usage: benchmark <file> [<file> ...]\n");
        return 1;
    }

    std::printf("  %-20s %9s %9s %7s %8s %8s %11s\n",
                "file", "original", "packed", "ratio",
                "entropy", "bits/B", "time");
    std::printf("  %s\n", string(78, '-').c_str());

    for (int i = 1; i < argc; i++) {
        benchmarkFile(argv[i]);
    }
    return 0;
}
