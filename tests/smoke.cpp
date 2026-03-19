#include <cassert>
#include <cstdlib>
#include <string>

#include "clargs/clargs.hpp"

namespace {

void test_basic_parse() {
    clargs::parser parser("smoke");
    parser.flag("verbose", "--verbose", 'v');
    parser.option<int>("port", "--port", 'p').required();
    parser.option<std::string>("host", "--host").default_value("127.0.0.1");
    parser.positional<std::string>("input").required();

    const char *argv[] = {"smoke", "-vv", "--port=8080", "file.txt"};
    auto result = parser.parse(4, argv);
    assert(result);

    const auto &parsed = result.value();
    assert(parsed.count("verbose") == 2);
    assert(parsed.get<int>("port") == 8080);
    assert(parsed.get<std::string>("host") == "127.0.0.1");
    assert(parsed.get<std::string>("input") == "file.txt");
}

void test_multi_option_and_terminator() {
    clargs::parser parser("smoke");
    parser.multi_option<std::string>("include", "--include", 'I');
    parser.positional<std::string>("path").required();

    const char *argv[] = {"smoke", "-Iinc1", "--include", "inc2", "--", "-literal"};
    auto result = parser.parse(6, argv);
    assert(result);

    const auto &includes = result.value().get_all<std::string>("include");
    assert(includes.size() == 2);
    assert(includes[0] == "inc1");
    assert(includes[1] == "inc2");
    assert(result.value().get<std::string>("path") == "-literal");
}

void test_duplicate_option_error() {
    clargs::parser parser("smoke");
    parser.option<int>("port", "--port", 'p');

    const char *argv[] = {"smoke", "--port", "80", "--port", "81"};
    auto result = parser.parse(5, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::duplicate_option);
}

void test_required_error() {
    clargs::parser parser("smoke");
    parser.option<int>("port", "--port", 'p').required();

    const char *argv[] = {"smoke"};
    auto result = parser.parse(1, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::missing_required);
}

void test_subcommand_dispatch() {
    clargs::parser parser("tool");
    parser.flag("verbose", "--verbose", 'v');
    auto &build = parser.add_command("build", "Build artifacts");
    build.option<int>("jobs", "--jobs", 'j').required();

    const char *argv[] = {"tool", "-v", "build", "--jobs", "4"};
    auto result = parser.parse(5, argv);
    assert(result);
    assert(result.value().count("verbose") == 1);
    assert(result.value().selected_command() == "build");
    assert(result.value().subcommand_result() != nullptr);
    assert(result.value().subcommand_result()->get<int>("jobs") == 4);
}

} // namespace

int main() {
    test_basic_parse();
    test_multi_option_and_terminator();
    test_duplicate_option_error();
    test_required_error();
    test_subcommand_dispatch();
    return EXIT_SUCCESS;
}
