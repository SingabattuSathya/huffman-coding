#include <iostream>
#include <string>

namespace {

void printUsage(std::ostream& out) {
    out << "Usage:\n"
        << "  huff compress   <input> <output>\n"
        << "  huff decompress <input> <output>\n"
        << "  huff --help\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(std::cerr);
        return 1;
    }

    const std::string command = argv[1];

    if (command == "--help" || command == "-h") {
        printUsage(std::cout);
        return 0;
    }

    // Real command dispatch (compress / decompress) is wired up in a later step.
    std::cerr << "huff: unknown or unsupported command: " << command << "\n\n";
    printUsage(std::cerr);
    return 1;
}
