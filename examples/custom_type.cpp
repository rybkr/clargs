#include <iostream>
#include <string>
#include <string_view>

#include "clargs/clargs.hpp"

namespace {

struct endpoint {
    std::string host;
    int port;
};

clargs::expected<endpoint, clargs::parse_error> parse_endpoint_impl(std::string_view value) {
    const auto colon = value.find(':');
    if (colon == std::string_view::npos || colon == 0 || colon + 1 >= value.size()) {
        return clargs::parse_error{clargs::error_code::invalid_value, "endpoint must look like host:port",
                                   std::string(value)};
    }

    endpoint parsed{};
    parsed.host = std::string(value.substr(0, colon));

    auto port = clargs::from_string<int>(value.substr(colon + 1));
    if (!port) {
        return port.error();
    }
    parsed.port = port.value();
    return parsed;
}

} // namespace

namespace clargs {

template<>
expected<endpoint, parse_error> from_string<endpoint>(std::string_view value) {
    return parse_endpoint_impl(value);
}

} // namespace clargs

int main(int argc, char **argv) {
    clargs::parser parser("custom_type");
    parser.description("Exercise custom type conversion");
    parser.option<endpoint>("endpoint", "--endpoint", 'e').help("Server endpoint").value_name("host:port").required();
    parser.flag("dry_run", "--dry-run", 'n').help("Print parsed data only");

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
    const auto &ep = args.get<endpoint>("endpoint");
    std::cout << "host: " << ep.host << '\n';
    std::cout << "port: " << ep.port << '\n';
    std::cout << "dry-run: " << (args.has("dry_run") ? "yes" : "no") << '\n';
    return 0;
}
