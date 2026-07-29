#pragma once

#include <string>

namespace huff {

using std::string;

// Compresses the file at inPath and writes the .huff result to outPath.
// Returns false if the input can't be read or the output can't be written.
bool compress(const string& inPath, const string& outPath);

}  // namespace huff
