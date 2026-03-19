#ifndef ERROR_HPP_027D8A6BF2EBAFAE
#define ERROR_HPP_027D8A6BF2EBAFAE

#include <string>

namespace clargs {

enum class error_code {
    none = 0,
    unknown_option,
    missing_value,
    duplicate_option,
    missing_required,
    invalid_value,
    unexpected_argument,
    ambiguous_command,
    unknown_command,
    invalid_configuration,
    help_requested,
    version_requested,
};

struct parse_error {
    error_code code{error_code::none};
    std::string message{};
    std::string token{};
};

[[nodiscard]] const char *to_string(error_code code) noexcept;

} // namespace clargs

#endif // ERROR_HPP_027D8A6BF2EBAFAE
