#pragma once

#include <string>

namespace huff {

using std::string;

// Decompresses the .huff file at inPath and writes the original data to outPath.
// Returns false if the input can't be read, isn't a valid .huff file, or the
// output can't be written.
bool decompress(const string& inPath, const string& outPath);

}  // namespace huff
