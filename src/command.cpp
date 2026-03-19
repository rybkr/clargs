#include "clargs/command.hpp"

#include <utility>

namespace clargs {

command::command() = default;

command::command(std::string_view name) { state_.name = std::string(name); }

command::~command() = default;

command &command::description(std::string_view text) {
    state_.description = std::string(text);
    return *this;
}

flag_handle command::flag(std::string_view id, std::string_view long_name, std::optional<char> short_name) {
    detail::option_spec spec{};
    spec.kind_value = detail::option_spec::kind::flag;
    spec.id = std::string(id);
    spec.long_name = std::string(long_name);
    spec.short_name = short_name;
    return flag_handle(&add_option(std::move(spec)));
}

command &command::add_command(std::string_view name, std::string_view help_text) {
    auto child = std::make_unique<command>(name);
    child->description(help_text);
    subcommands_.push_back(std::move(child));
    return *subcommands_.back();
}

expected<parse_result, parse_error> command::parse(int argc, char **argv) const {
    return parse(argc, const_cast<const char *const *>(argv));
}

expected<parse_result, parse_error> command::parse(int argc, const char *const *argv) const {
    parse_result result{};

    if (argc < 0) {
        return parse_error{error_code::invalid_configuration, "argc must be non-negative", {}};
    }

    if (argc > 0 && argv != nullptr && argv[0] != nullptr && state_.name.empty()) {
        result.set_selected_command(std::string{});
    }

    return result;
}

detail::option_spec &command::add_option(detail::option_spec spec) {
    state_.options.push_back(std::move(spec));
    return state_.options.back();
}

} // namespace clargs
