#include "clargs/parser.hpp"

namespace clargs {

parser::parser(std::string_view program_name) : program_name_(program_name) {}

parser &parser::version(std::string_view text) {
    version_ = std::string(text);
    return *this;
}

parser &parser::allow_help_flag(bool enabled) {
    propagate_help_flag(enabled);
    return *this;
}

std::string_view parser::program_name() const noexcept { return program_name_; }

std::string_view parser::version_text() const noexcept { return version_; }

std::string parser::display_name(const char *const *argv) const {
    if (!program_name_.empty()) {
        return program_name_;
    }
    return command::display_name(argv);
}

} // namespace clargs
