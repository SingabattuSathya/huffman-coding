#include "huffman/HuffmanTree.h"

#include <algorithm>
#include <memory>
#include <vector>

namespace huff {

using std::make_heap;
using std::make_unique;
using std::pop_heap;
using std::push_heap;
using std::unique_ptr;
using std::vector;

// Note: std::move stays qualified on purpose. Compilers warn about an
// unqualified move() (it's an easy source of bugs), so we keep the std:: here.

namespace {

struct Node {
    uint64_t freq;
    int order;   // tie-breaker so the tree is built deterministically
    unique_ptr<Node> left;
    unique_ptr<Node> right;

    bool isLeaf() const { return !left && !right; }
};

// Ordering for a min-heap kept in a vector: the "smallest" node (lowest
// frequency, then lowest order) should compare as greatest so that std::pop_heap
// moves it to the back where we can pull it off. Equal frequencies fall back to
// the order value to keep the build deterministic.
bool higherPriority(const unique_ptr<Node>& a,
                    const unique_ptr<Node>& b) {
    if (a->freq != b->freq) {
        return a->freq > b->freq;
    }
    return a->order > b->order;
}

// Pop the smallest node out of the heap and return it.
unique_ptr<Node> popMin(vector<unique_ptr<Node>>& heap) {
    pop_heap(heap.begin(), heap.end(), higherPriority);
    unique_ptr<Node> node = std::move(heap.back());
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
    vector<unique_ptr<Node>> heap;
    for (int sym = 0; sym < 256; sym++) {
        if (freq[sym] > 0) {
            auto leaf = make_unique<Node>();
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

    make_heap(heap.begin(), heap.end(), higherPriority);

    // Merge the two lowest-frequency nodes until a single tree remains. Internal
    // nodes take order values from 256 up so they never collide with leaves.
    int nextOrder = 256;
    while (heap.size() > 1) {
        auto a = popMin(heap);
        auto b = popMin(heap);

        auto parent = make_unique<Node>();
        parent->freq = a->freq + b->freq;
        parent->order = nextOrder++;
        parent->left = std::move(a);
        parent->right = std::move(b);

        heap.push_back(std::move(parent));
        push_heap(heap.begin(), heap.end(), higherPriority);
    }

    collectLengths(heap.front().get(), 0, lengths);
    return lengths;
}

}  // namespace huff
