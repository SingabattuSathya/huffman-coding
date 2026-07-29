#include <iostream>
#include <string>

using std::cerr;
using std::cout;
using std::string;

static void printUsage() {
    cout << "Usage:\n"
         << "  huff compress   <input> <output>\n"
         << "  huff decompress <input> <output>\n"
         << "  huff --help\n";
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

    // compress / decompress are added in a later step.
    cerr << "huff: unknown command '" << command << "'\n\n";
    printUsage();
    return 1;
}
