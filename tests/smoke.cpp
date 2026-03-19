#include <cassert>
#include <cstdlib>
#include <stdexcept>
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
    assert(parsed.get_if<int>("port") != nullptr);
    assert(parsed.get_if<std::string>("port") == nullptr);
    assert(parsed.get<std::string>("host") == "127.0.0.1");
    assert(parsed.get<std::string>("input") == "file.txt");

    bool wrong_type_threw = false;
    try {
        (void)parsed.get<std::string>("port");
    } catch (const std::runtime_error &) {
        wrong_type_threw = true;
    }
    assert(wrong_type_threw);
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
    assert(result.value().get_all_if<std::string>("include") != nullptr);
    assert(result.value().get_all_if<int>("include") == nullptr);
    assert(result.value().get<std::string>("path") == "-literal");
}

void test_duplicate_option_error() {
    clargs::parser parser("smoke");
    parser.option<int>("port", "--port", 'p');

    const char *argv[] = {"smoke", "--port", "80", "--port", "81"};
    auto result = parser.parse(5, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::duplicate_option);
    assert(result.error().message == "duplicate option '--port'");
}

void test_required_error() {
    clargs::parser parser("smoke");
    parser.option<int>("port", "--port", 'p').required();

    const char *argv[] = {"smoke"};
    auto result = parser.parse(1, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::missing_required);
    assert(result.error().message == "missing required argument 'port'");
}

void test_subcommand_dispatch() {
    clargs::parser parser("tool");
    parser.flag("verbose", "--verbose", 'v');
    parser.option<std::string>("config", "--config").value_name("file");
    auto &build = parser.add_command("build", "Build artifacts");
    build.option<int>("jobs", "--jobs", 'j').required();

    const char *argv[] = {"tool", "-v", "--config", "tool.toml", "build", "--jobs", "4"};
    auto result = parser.parse(7, argv);
    assert(result);
    assert(result.value().count("verbose") == 1);
    assert(result.value().get<std::string>("config") == "tool.toml");
    assert(result.value().selected_command() == "build");
    assert(result.value().subcommand_result() != nullptr);
    assert(result.value().subcommand_result()->count("verbose") == 1);
    assert(result.value().subcommand_result()->get<std::string>("config") == "tool.toml");
    assert(result.value().subcommand_result()->get<int>("jobs") == 4);
}

void test_help_request() {
    clargs::parser parser("tool");
    parser.description("Example tool");
    parser.flag("verbose", "--verbose", 'v').help("Enable verbose mode");
    parser.option<int>("port", "--port", 'p').help("Port to bind").value_name("port");
    parser.positional<std::string>("input").help("Input file");

    const char *argv[] = {"tool", "--help"};
    auto result = parser.parse(2, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::help_requested);
    assert(result.error().message.find("Usage: tool [options] [input]") != std::string::npos);
    assert(result.error().message.find("-h, --help") != std::string::npos);
    assert(result.error().message.find("--port <port>") != std::string::npos);
}

void test_subcommand_help_request() {
    clargs::parser parser("tool");
    parser.flag("verbose", "--verbose", 'v').help("Enable verbose mode");
    auto &build = parser.add_command("build", "Build artifacts");
    build.option<int>("jobs", "--jobs", 'j').help("Parallel jobs").value_name("count");

    const char *argv[] = {"tool", "build", "--help"};
    auto result = parser.parse(3, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::help_requested);
    assert(result.error().message.find("Usage: tool build [options]") != std::string::npos);
    assert(result.error().message.find("--verbose") != std::string::npos);
    assert(result.error().message.find("--jobs <count>") != std::string::npos);
}

void test_global_option_after_subcommand_is_rejected_by_subcommand_parser() {
    clargs::parser parser("tool");
    parser.flag("verbose", "--verbose", 'v');
    auto &build = parser.add_command("build", "Build artifacts");
    build.option<int>("jobs", "--jobs", 'j').required();

    const char *argv[] = {"tool", "build", "--verbose", "--jobs", "4"};
    auto result = parser.parse(5, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::unknown_option);
    assert(result.error().token == "--verbose");
}

void test_invalid_configuration() {
    clargs::parser parser("tool");
    parser.flag("help", "--help", 'H');

    const char *argv[] = {"tool"};
    auto result = parser.parse(1, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::invalid_configuration);
}

void test_unknown_subcommand_error() {
    clargs::parser parser("tool");
    parser.add_command("build", "Build artifacts");

    const char *argv[] = {"tool", "deploy"};
    auto result = parser.parse(2, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::unknown_command);
    assert(result.error().token == "deploy");
    assert(result.error().message == "unknown command 'deploy'");
}

void test_program_name_used_in_help() {
    clargs::parser parser("clargs-demo");
    parser.flag("verbose", "--verbose", 'v');

    const char *argv[] = {"actual-binary", "--help"};
    auto result = parser.parse(2, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::help_requested);
    assert(result.error().message.find("Usage: clargs-demo [options]") != std::string::npos);
}

void test_version_request() {
    clargs::parser parser("tool");
    parser.version("1.2.3");

    const char *argv[] = {"tool", "--version"};
    auto result = parser.parse(2, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::version_requested);
    assert(result.error().message == "1.2.3");
}

void test_version_in_help() {
    clargs::parser parser("tool");
    parser.version("1.2.3");

    const char *argv[] = {"tool", "--help"};
    auto result = parser.parse(2, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::help_requested);
    assert(result.error().message.find("--version") != std::string::npos);
}

void test_unknown_option_error_message() {
    clargs::parser parser("tool");

    const char *argv[] = {"tool", "--bogus"};
    auto result = parser.parse(2, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::unknown_option);
    assert(result.error().message == "unknown option '--bogus'");
}

void test_missing_value_error_message() {
    clargs::parser parser("tool");
    parser.option<int>("port", "--port", 'p');

    const char *argv[] = {"tool", "--port"};
    auto result = parser.parse(2, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::missing_value);
    assert(result.error().message == "missing value for option '--port'");
}

void test_validator_error_message() {
    clargs::parser parser("tool");
    parser.option<int>("port", "--port", 'p').check([](int value) { return value > 0; }, "must be positive");

    const char *argv[] = {"tool", "--port", "-1"};
    auto result = parser.parse(3, argv);
    assert(!result);
    assert(result.error().code == clargs::error_code::invalid_value);
    assert(result.error().message == "invalid value for 'port': must be positive");
}

void test_repeated_options_accumulate() {
    clargs::parser parser("tool");
    parser.multi_option<std::string>("include", "--include", 'I').value_name("dir");

    const char *argv[] = {"tool", "--include", "src", "-Iinclude", "--include=tests"};
    auto result = parser.parse(6, argv);
    assert(result);

    const auto &includes = result.value().get_all<std::string>("include");
    assert(includes.size() == 3);
    assert(includes[0] == "src");
    assert(includes[1] == "include");
    assert(includes[2] == "tests");
    assert(result.value().count("include") == 3);
}

} // namespace

int main() {
    test_basic_parse();
    test_multi_option_and_terminator();
    test_duplicate_option_error();
    test_required_error();
    test_subcommand_dispatch();
    test_help_request();
    test_subcommand_help_request();
    test_global_option_after_subcommand_is_rejected_by_subcommand_parser();
    test_invalid_configuration();
    test_unknown_subcommand_error();
    test_program_name_used_in_help();
    test_version_request();
    test_version_in_help();
    test_unknown_option_error_message();
    test_missing_value_error_message();
    test_validator_error_message();
    test_repeated_options_accumulate();
    return EXIT_SUCCESS;
}
