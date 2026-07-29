#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace huff {

using std::string;
using std::vector;

// Reads a whole file into memory as raw bytes. Works for any file type since we
// open in binary mode. Returns false if the file can't be opened.
bool readFile(const string& path, vector<uint8_t>& out);

// Writes the given bytes to a file, overwriting anything already there.
// Returns false if the file can't be opened for writing.
bool writeFile(const string& path, const vector<uint8_t>& data);

}  // namespace huff
