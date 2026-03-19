#include "clargs/error.hpp"

namespace clargs {

const char *to_string(error_code code) noexcept {
    switch (code) {
    case error_code::none:
        return "none";
    case error_code::unknown_option:
        return "unknown_option";
    case error_code::missing_value:
        return "missing_value";
    case error_code::duplicate_option:
        return "duplicate_option";
    case error_code::missing_required:
        return "missing_required";
    case error_code::invalid_value:
        return "invalid_value";
    case error_code::unexpected_argument:
        return "unexpected_argument";
    case error_code::ambiguous_command:
        return "ambiguous_command";
    case error_code::unknown_command:
        return "unknown_command";
    case error_code::invalid_configuration:
        return "invalid_configuration";
    case error_code::help_requested:
        return "help_requested";
    case error_code::version_requested:
        return "version_requested";
    }
    return "unknown_error_code";
}

} // namespace clargs
