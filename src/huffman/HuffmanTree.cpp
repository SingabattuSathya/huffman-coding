#include "huffman/HuffmanTree.h"

#include <algorithm>
#include <memory>
#include <vector>

namespace huff {

namespace {

struct Node {
    uint64_t freq;
    int order;   // tie-breaker so the tree is built deterministically
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;

    bool isLeaf() const { return !left && !right; }
};

// Ordering for a min-heap kept in a vector: the "smallest" node (lowest
// frequency, then lowest order) should compare as greatest so that std::pop_heap
// moves it to the back where we can pull it off. Equal frequencies fall back to
// the order value to keep the build deterministic.
bool higherPriority(const std::unique_ptr<Node>& a,
                    const std::unique_ptr<Node>& b) {
    if (a->freq != b->freq) {
        return a->freq > b->freq;
    }
    return a->order > b->order;
}

// Pop the smallest node out of the heap and return it.
std::unique_ptr<Node> popMin(std::vector<std::unique_ptr<Node>>& heap) {
    std::pop_heap(heap.begin(), heap.end(), higherPriority);
    std::unique_ptr<Node> node = std::move(heap.back());
    heap.pop_back();
    return node;
}

// Walk the tree and record the depth of each leaf, which is its code length.
// For leaves we stored the symbol value in `order`.
void collectLengths(const Node* node, int depth, CodeLengths& lengths) {
    if (node->isLeaf()) {
        lengths[node->order] = static_cast<uint8_t>(depth);
        return;
    }
    collectLengths(node->left.get(), depth + 1, lengths);
    collectLengths(node->right.get(), depth + 1, lengths);
}

}  // namespace

CodeLengths buildCodeLengths(const FrequencyTable& freq) {
    CodeLengths lengths{};   // all zeros: symbols not present stay at length 0

    // One leaf per symbol that actually appears. For a leaf, `order` doubles as
    // the symbol value (0..255).
    std::vector<std::unique_ptr<Node>> heap;
    for (int sym = 0; sym < 256; sym++) {
        if (freq[sym] > 0) {
            auto leaf = std::make_unique<Node>();
            leaf->freq = freq[sym];
            leaf->order = sym;
            heap.push_back(std::move(leaf));
        }
    }

    if (heap.empty()) {
        return lengths;   // empty input, nothing to encode
    }
    if (heap.size() == 1) {
        // A single symbol has no branch to descend, so give it a 1-bit code.
        lengths[heap.front()->order] = 1;
        return lengths;
    }

    std::make_heap(heap.begin(), heap.end(), higherPriority);

    // Merge the two lowest-frequency nodes until a single tree remains. Internal
    // nodes take order values from 256 up so they never collide with leaves.
    int nextOrder = 256;
    while (heap.size() > 1) {
        auto a = popMin(heap);
        auto b = popMin(heap);

        auto parent = std::make_unique<Node>();
        parent->freq = a->freq + b->freq;
        parent->order = nextOrder++;
        parent->left = std::move(a);
        parent->right = std::move(b);

        heap.push_back(std::move(parent));
        std::push_heap(heap.begin(), heap.end(), higherPriority);
    }

    collectLengths(heap.front().get(), 0, lengths);
    return lengths;
}

}  // namespace huff
