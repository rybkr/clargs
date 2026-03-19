#include "clargs/parser.hpp"

namespace clargs {

parser::parser(std::string_view program_name) : program_name_(program_name) {}

parser &parser::version(std::string_view text) {
    version_ = std::string(text);
    return *this;
}

parser &parser::allow_help_flag(bool enabled) {
    allow_help_flag_ = enabled;
    return *this;
}

std::string_view parser::program_name() const noexcept { return program_name_; }

std::string_view parser::version_text() const noexcept { return version_; }

bool parser::help_flag_enabled() const noexcept { return allow_help_flag_; }

} // namespace clargs
