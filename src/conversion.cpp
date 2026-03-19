#include "clargs/option.hpp"

#include <charconv>
#include <sstream>
#include <string>
#include <system_error>
#include <type_traits>

namespace clargs {

namespace {

template <typename T> expected<T, parse_error> parse_integral(std::string_view value) {
    T parsed{};
    const auto *begin = value.data();
    const auto *end = value.data() + value.size();
    auto result = std::from_chars(begin, end, parsed);
    if (result.ec != std::errc{} || result.ptr != end) {
        return parse_error{error_code::invalid_value, "invalid integer value", std::string(value)};
    }
    return parsed;
}

template <typename T> expected<T, parse_error> parse_streamed(std::string_view value) {
    std::istringstream stream{std::string(value)};
    T parsed{};
    stream >> parsed;
    if (!stream || !stream.eof()) {
        return parse_error{error_code::invalid_value, "invalid value", std::string(value)};
    }
    return parsed;
}

} // namespace

template <typename T> expected<T, parse_error> from_string(std::string_view value) {
    if constexpr (std::is_same_v<T, std::string>) {
        return std::string(value);
    } else if constexpr (std::is_same_v<T, std::string_view>) {
        return value;
    } else if constexpr (std::is_same_v<T, bool>) {
        if (value == "true" || value == "1") {
            return true;
        }
        if (value == "false" || value == "0") {
            return false;
        }
        return parse_error{error_code::invalid_value, "invalid boolean value", std::string(value)};
    } else if constexpr (std::is_integral_v<T>) {
        return parse_integral<T>(value);
    } else if constexpr (std::is_floating_point_v<T>) {
        return parse_streamed<T>(value);
    } else {
        return parse_streamed<T>(value);
    }
}

template expected<std::string, parse_error> from_string<std::string>(std::string_view value);
template expected<std::string_view, parse_error> from_string<std::string_view>(std::string_view value);
template expected<bool, parse_error> from_string<bool>(std::string_view value);
template expected<int, parse_error> from_string<int>(std::string_view value);
template expected<long, parse_error> from_string<long>(std::string_view value);
template expected<long long, parse_error> from_string<long long>(std::string_view value);
template expected<unsigned, parse_error> from_string<unsigned>(std::string_view value);
template expected<unsigned long, parse_error> from_string<unsigned long>(std::string_view value);
template expected<unsigned long long, parse_error> from_string<unsigned long long>(std::string_view value);
template expected<float, parse_error> from_string<float>(std::string_view value);
template expected<double, parse_error> from_string<double>(std::string_view value);

} // namespace clargs
