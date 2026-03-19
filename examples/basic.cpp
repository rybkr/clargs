#include <iostream>

#include "clargs/clargs.hpp"

int main(int argc, char **argv) {
    clargs::parser parser("basic");
    parser.description("Minimal clargs example");
    parser.flag("verbose", "--verbose", 'v').help("Enable verbose output");
    parser.option<int>("port", "--port", 'p').help("Port to bind").required(false);

    auto result = parser.parse(argc, argv);
    if (!result) {
        std::cerr << "parse failed: " << result.error().message << '\n';
        return 1;
    }

    std::cout << "clargs init scaffold is wired up\n";
    return 0;
}
