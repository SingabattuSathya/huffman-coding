#include "io/FileIO.h"

#include <fstream>
#include <iterator>

namespace huff {

using std::ifstream;
using std::ios;
using std::istreambuf_iterator;
using std::ofstream;

bool readFile(const string& path, vector<uint8_t>& out) {
    ifstream in(path, ios::binary);
    if (!in) {
        return false;
    }

    // Read everything from the current position to the end in one go.
    out.assign(istreambuf_iterator<char>(in),
               istreambuf_iterator<char>());
    return true;
}

bool writeFile(const string& path, const vector<uint8_t>& data) {
    ofstream out(path, ios::binary);
    if (!out) {
        return false;
    }

    if (!data.empty()) {
        out.write(reinterpret_cast<const char*>(data.data()), data.size());
    }
    return static_cast<bool>(out);
}

}  // namespace huff
