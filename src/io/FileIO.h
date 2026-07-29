#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace huff {

// Reads a whole file into memory as raw bytes. Works for any file type since we
// open in binary mode. Returns false if the file can't be opened.
bool readFile(const std::string& path, std::vector<uint8_t>& out);

// Writes the given bytes to a file, overwriting anything already there.
// Returns false if the file can't be opened for writing.
bool writeFile(const std::string& path, const std::vector<uint8_t>& data);

}  // namespace huff
