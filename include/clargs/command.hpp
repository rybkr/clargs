#ifndef COMMAND_HPP_21735ACD0858350A
#define COMMAND_HPP_21735ACD0858350A

#include "clargs/error.hpp"
#include "clargs/expected.hpp"
#include "clargs/option.hpp"
#include "clargs/result.hpp"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace clargs {

namespace detail {

struct command_state {
    std::string name{};
    std::string description{};
    std::vector<option_spec> options{};
};

} // namespace detail

class command {
  public:
    command();
    explicit command(std::string_view name);
    virtual ~command();

    command &description(std::string_view text);

    flag_handle flag(std::string_view id, std::string_view long_name, std::optional<char> short_name = std::nullopt);

    template<typename T>
    option_handle<T> option(std::string_view id, std::string_view long_name,
                            std::optional<char> short_name = std::nullopt, parser_fn<T> parser = {});

    template<typename T>
    multi_option_handle<T> multi_option(std::string_view id, std::string_view long_name,
                                        std::optional<char> short_name = std::nullopt, parser_fn<T> parser = {});

    template<typename T> positional_handle positional(std::string_view id, parser_fn<T> parser = {});

    command &add_command(std::string_view name, std::string_view help_text = {});

    expected<parse_result, parse_error> parse(int argc, char **argv) const;
    expected<parse_result, parse_error> parse(int argc, const char *const *argv) const;

    [[nodiscard]] const detail::command_state &state() const noexcept { return state_; }
    [[nodiscard]] const std::vector<std::unique_ptr<command>> &subcommands() const noexcept { return subcommands_; }
    [[nodiscard]] bool help_flag_enabled() const noexcept { return allow_help_flag_; }
    [[nodiscard]] virtual std::string display_name(const char *const *argv) const;
    [[nodiscard]] virtual std::string_view version_text() const noexcept;
    [[nodiscard]] const command *parent() const noexcept { return parent_; }

  protected:
    void set_help_flag_enabled(bool enabled) noexcept { allow_help_flag_ = enabled; }
    void propagate_help_flag(bool enabled) noexcept;
    detail::option_spec &add_option(detail::option_spec spec);
    detail::command_state state_{};
    std::vector<std::unique_ptr<command>> subcommands_{};
    bool allow_help_flag_{true};
    const command *parent_{nullptr};
};

template<typename T>
option_handle<T> command::option(std::string_view id, std::string_view long_name, std::optional<char> short_name,
                                 parser_fn<T> parser) {
    detail::option_spec spec{};
    spec.kind_value = detail::option_spec::kind::option;
    spec.id = std::string(id);
    spec.long_name = std::string(long_name);
    spec.short_name = short_name;
    if (parser) {
        spec.converter = [parser = std::move(parser)](std::string_view value) -> expected<std::any, parse_error> {
            auto actual = parser(value);
            if (!actual) {
                return actual.error();
            }
            return std::any(std::move(actual.value()));
        };
    } else {
        spec.converter = [](std::string_view value) -> expected<std::any, parse_error> {
            auto actual = from_string<T>(value);
            if (!actual) {
                return actual.error();
            }
            return std::any(std::move(actual.value()));
        };
    }
    return option_handle<T>(&add_option(std::move(spec)));
}

template<typename T>
multi_option_handle<T> command::multi_option(std::string_view id, std::string_view long_name,
                                             std::optional<char> short_name, parser_fn<T> parser) {
    detail::option_spec spec{};
    spec.kind_value = detail::option_spec::kind::multi_option;
    spec.id = std::string(id);
    spec.long_name = std::string(long_name);
    spec.short_name = short_name;
    if (parser) {
        spec.converter = [parser = std::move(parser)](std::string_view value) -> expected<std::any, parse_error> {
            auto actual = parser(value);
            if (!actual) {
                return actual.error();
            }
            return std::any(std::move(actual.value()));
        };
    } else {
        spec.converter = [](std::string_view value) -> expected<std::any, parse_error> {
            auto actual = from_string<T>(value);
            if (!actual) {
                return actual.error();
            }
            return std::any(std::move(actual.value()));
        };
    }
    spec.append_value = [](std::any &bucket, std::any value) {
        if (!bucket.has_value()) {
            bucket = std::vector<T>{};
        }
        auto &values = *std::any_cast<std::vector<T>>(&bucket);
        values.push_back(std::any_cast<T>(std::move(value)));
    };
    return multi_option_handle<T>(&add_option(std::move(spec)));
}

template<typename T> positional_handle command::positional(std::string_view id, parser_fn<T> parser) {
    detail::option_spec spec{};
    spec.kind_value = detail::option_spec::kind::positional;
    spec.id = std::string(id);
    if (parser) {
        spec.converter = [parser = std::move(parser)](std::string_view value) -> expected<std::any, parse_error> {
            auto actual = parser(value);
            if (!actual) {
                return actual.error();
            }
            return std::any(std::move(actual.value()));
        };
    } else {
        spec.converter = [](std::string_view value) -> expected<std::any, parse_error> {
            auto actual = from_string<T>(value);
            if (!actual) {
                return actual.error();
            }
            return std::any(std::move(actual.value()));
        };
    }
    return positional_handle(&add_option(std::move(spec)));
}

} // namespace clargs

#endif // COMMAND_HPP_21735ACD0858350A
