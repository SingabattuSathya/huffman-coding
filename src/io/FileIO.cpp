#include "io/FileIO.h"

#include <fstream>

namespace huff {

bool readFile(const std::string& path, std::vector<uint8_t>& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return false;
    }

    // Read everything from the current position to the end in one go.
    out.assign(std::istreambuf_iterator<char>(in),
               std::istreambuf_iterator<char>());
    return true;
}

bool writeFile(const std::string& path, const std::vector<uint8_t>& data) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        return false;
    }

    if (!data.empty()) {
        out.write(reinterpret_cast<const char*>(data.data()), data.size());
    }
    return static_cast<bool>(out);
}

}  // namespace huff
