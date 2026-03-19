#include <iostream>
#include <string>

#include "clargs/clargs.hpp"

int main(int argc, char **argv) {
    clargs::parser parser("repeated_and_validated");
    parser.description("Exercise repeated options, defaults, and validators");
    parser.multi_option<std::string>("include", "--include", 'I')
        .help("Add an include directory")
        .value_name("dir");
    parser.option<int>("threads", "--threads", 'j')
        .help("Worker thread count")
        .value_name("count")
        .default_value(4)
        .check([](int value) { return value > 0; }, "must be positive");
    parser.positional<std::string>("input").help("Input file").required();

    auto result = parser.parse(argc, argv);
    if (!result) {
        if (result.error().code == clargs::error_code::help_requested ||
            result.error().code == clargs::error_code::version_requested) {
            std::cout << result.error().message << '\n';
            return 0;
        }
        std::cerr << "parse failed: " << result.error().message << '\n';
        return 1;
    }

    const auto &args = result.value();
    std::cout << "threads: " << args.get<int>("threads") << '\n';
    std::cout << "input: " << args.get<std::string>("input") << '\n';
    if (const auto *includes = args.get_all_if<std::string>("include")) {
        for (const auto &include : *includes) {
            std::cout << "include: " << include << '\n';
        }
    }
    return 0;
}
