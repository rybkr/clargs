#include <iostream>
#include <string>

#include "clargs/clargs.hpp"

int main(int argc, char **argv) {
    clargs::parser parser("basic");
    parser.description("Minimal clargs example");
    parser.version("0.1.0");
    parser.flag("verbose", "--verbose", 'v').help("Enable verbose output");
    parser.option<int>("port", "--port", 'p').help("Port to bind").value_name("port").default_value(8080);
    parser.positional<std::string>("input").help("Input file").required();

    auto result = parser.parse(argc, argv);
    if (!result) {
        if (result.error().code == clargs::error_code::help_requested ||
            result.error().code == clargs::error_code::version_requested) {
            std::cout << result.error().message;
            if (result.error().message.empty() || result.error().message.back() != '\n') {
                std::cout << '\n';
            }
            return 0;
        }
        std::cerr << "parse failed: " << result.error().message << '\n';
        return 1;
    }

    std::cout << "verbose count: " << result.value().count("verbose") << '\n';
    std::cout << "port: " << result.value().get<int>("port") << '\n';
    std::cout << "input: " << result.value().get<std::string>("input") << '\n';
    return 0;
}
