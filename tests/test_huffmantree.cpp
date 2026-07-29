// Tests for Huffman tree construction and the code lengths it produces.
// We only check lengths here; the actual canonical codes come in the next step.

#include "huffman/Frequencies.h"
#include "huffman/HuffmanTree.h"

#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

using namespace huff;

static std::vector<uint8_t> bytesOf(const std::string& s) {
    return std::vector<uint8_t>(s.begin(), s.end());
}

// A valid, complete prefix code satisfies the Kraft equality: the code lengths
// must give sum(2^-len) == 1 over all used symbols. This is a strong sanity
// check that the tree is well formed. We test it with integer math by scaling
// everything by 2^maxLen.
static bool satisfiesKraft(const CodeLengths& lengths) {
    int maxLen = 0;
    for (uint8_t len : lengths) {
        if (len > maxLen) maxLen = len;
    }
    if (maxLen == 0) return true;   // no symbols used

    uint64_t total = 0;
    for (uint8_t len : lengths) {
        if (len > 0) {
            total += (uint64_t(1) << (maxLen - len));
        }
    }
    return total == (uint64_t(1) << maxLen);
}

static void testReadmeExample() {
    // "BCAADDDCCACACAC": C is most common, B is rarest.
    CodeLengths lengths = buildCodeLengths(countFrequencies(bytesOf("BCAADDDCCACACAC")));

    // Every used symbol has a length; unused ones stay at 0.
    assert(lengths['A'] > 0 && lengths['B'] > 0 && lengths['C'] > 0 && lengths['D'] > 0);
    assert(lengths['Z'] == 0);

    // The most frequent symbol should have the shortest code, the rarest the
    // longest (or tied for longest).
    assert(lengths['C'] <= lengths['A']);
    assert(lengths['A'] <= lengths['B']);
    assert(lengths['B'] >= lengths['D']);

    assert(satisfiesKraft(lengths));
}

static void testEmpty() {
    CodeLengths lengths = buildCodeLengths(countFrequencies({}));
    for (uint8_t len : lengths) {
        assert(len == 0);
    }
}

static void testSingleSymbol() {
    // A file of only one distinct byte should give that byte a 1-bit code.
    CodeLengths lengths = buildCodeLengths(countFrequencies(bytesOf("aaaaaaa")));
    assert(lengths['a'] == 1);
    for (int sym = 0; sym < 256; sym++) {
        if (sym != 'a') assert(lengths[sym] == 0);
    }
}

static void testTwoSymbols() {
    CodeLengths lengths = buildCodeLengths(countFrequencies(bytesOf("abababab")));
    assert(lengths['a'] == 1 && lengths['b'] == 1);
    assert(satisfiesKraft(lengths));
}

static void testDeterministic() {
    // Same input must always give the same lengths.
    auto data = countFrequencies(bytesOf("the quick brown fox jumps over the lazy dog"));
    CodeLengths first = buildCodeLengths(data);
    CodeLengths second = buildCodeLengths(data);
    assert(first == second);
    assert(satisfiesKraft(first));
}

int main() {
    testReadmeExample();
    testEmpty();
    testSingleSymbol();
    testTwoSymbols();
    testDeterministic();
    std::puts("test_huffmantree: all checks passed");
    return 0;
}
