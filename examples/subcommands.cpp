#include <iostream>
#include <string>

#include "clargs/clargs.hpp"

int main(int argc, char **argv) {
    clargs::parser parser("subcommands");
    parser.description("Exercise global options and one-level subcommands");
    parser.version("0.1.0");
    parser.flag("verbose", "--verbose", 'v').help("Enable verbose output");
    parser.option<std::string>("config", "--config").help("Config file").value_name("file");

    auto &build = parser.add_command("build", "Build an artifact");
    build.option<std::string>("target", "--target", 't').help("Build target").value_name("name").required();

    auto &serve = parser.add_command("serve", "Run the server");
    serve.option<int>("port", "--port", 'p').help("Port to bind").value_name("port").default_value(8080);
    serve.positional<std::string>("root").help("Content root").required();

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
    std::cout << "verbose count: " << args.count("verbose") << '\n';
    if (const auto *config = args.get_if<std::string>("config")) {
        std::cout << "config: " << *config << '\n';
    }

    if (args.selected_command() == "build" && args.subcommand_result() != nullptr) {
        const auto &build_args = *args.subcommand_result();
        std::cout << "build target: " << build_args.get<std::string>("target") << '\n';
    }

    if (args.selected_command() == "serve" && args.subcommand_result() != nullptr) {
        const auto &serve_args = *args.subcommand_result();
        std::cout << "port: " << serve_args.get<int>("port") << '\n';
        std::cout << "root: " << serve_args.get<std::string>("root") << '\n';
    }

    return 0;
}
