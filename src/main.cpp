#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>

#include "Decoder.h"
#include "Encoder.h"
#include "io/FileIO.h"

using namespace huff;

using std::cerr;
using std::cout;
using std::fixed;
using std::setprecision;
using std::string;
using std::vector;

static void printUsage() {
    cout << "Usage:\n"
         << "  huff compress   <input> <output>\n"
         << "  huff decompress <input> <output>\n"
         << "  huff --help\n";
}

// Return a file's size in bytes, or 0 if it can't be read.
static uint64_t fileSize(const string& path) {
    vector<uint8_t> data;
    if (!readFile(path, data)) {
        return 0;
    }
    return data.size();
}

static int runCompress(const string& input, const string& output) {
    if (!compress(input, output)) {
        cerr << "huff: failed to compress '" << input << "'\n";
        return 1;
    }

    uint64_t before = fileSize(input);
    uint64_t after = fileSize(output);
    cout << "Compressed " << before << " -> " << after << " bytes";
    if (before > 0) {
        double saved = (1.0 - static_cast<double>(after) / before) * 100.0;
        cout << " (" << fixed << setprecision(1) << saved << "% saved)";
    }
    cout << "\n";
    return 0;
}

static int runDecompress(const string& input, const string& output) {
    if (!decompress(input, output)) {
        cerr << "huff: failed to decompress '" << input << "'\n";
        return 1;
    }
    cout << "Decompressed " << input << " -> " << output << "\n";
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return 1;
    }

    string command = argv[1];

    if (command == "--help" || command == "-h") {
        printUsage();
        return 0;
    }

    if (command == "compress" || command == "decompress") {
        if (argc != 4) {
            cerr << "huff: '" << command << "' needs an input and an output file\n\n";
            printUsage();
            return 1;
        }
        string input = argv[2];
        string output = argv[3];
        return command == "compress" ? runCompress(input, output)
                                     : runDecompress(input, output);
    }

    cerr << "huff: unknown command '" << command << "'\n\n";
    printUsage();
    return 1;
}
