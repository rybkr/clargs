#ifndef OPTION_HPP_271C32B6E13B7144
#define OPTION_HPP_271C32B6E13B7144

#include <any>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "clargs/error.hpp"
#include "clargs/expected.hpp"

namespace clargs {

namespace detail {

struct option_spec {
    enum class kind { flag, option, multi_option, positional };

    kind kind_value{kind::flag};
    std::string id{};
    std::string long_name{};
    std::optional<char> short_name{};
    std::string help{};
    std::string value_name{};
    bool required{false};
    bool has_default{false};
    std::any default_value{};
    std::string validator_message{};
    std::function<bool(const std::any &)> validator{};
    std::function<expected<std::any, parse_error>(std::string_view)> converter{};
    std::function<void(std::any &, std::any)> append_value{};
};

} // namespace detail

template <typename T> using parser_fn = std::function<expected<T, parse_error>(std::string_view)>;

template <typename T> using validator_fn = std::function<bool(const T &)>;

template <typename T> expected<T, parse_error> from_string(std::string_view value);

template <typename T> class option_handle {
  public:
    explicit option_handle(detail::option_spec *spec = nullptr) : spec_(spec) {}

    option_handle &help(std::string_view text) {
        if (spec_ != nullptr) {
            spec_->help = std::string(text);
        }
        return *this;
    }

    option_handle &required(bool value = true) {
        if (spec_ != nullptr) {
            spec_->required = value;
        }
        return *this;
    }

    option_handle &default_value(T value) {
        if (spec_ != nullptr) {
            spec_->has_default = true;
            spec_->default_value = std::move(value);
        }
        return *this;
    }

    option_handle &value_name(std::string_view text) {
        if (spec_ != nullptr) {
            spec_->value_name = std::string(text);
        }
        return *this;
    }

    option_handle &check(validator_fn<T> fn, std::string_view message) {
        if (spec_ != nullptr) {
            spec_->validator_message = std::string(message);
            spec_->validator = [fn = std::move(fn)](const std::any &value_any) {
                auto value = std::any_cast<const T>(&value_any);
                return value != nullptr && fn(*value);
            };
        }
        return *this;
    }

  private:
    detail::option_spec *spec_{nullptr};
};

template <typename T> class multi_option_handle {
  public:
    explicit multi_option_handle(detail::option_spec *spec = nullptr) : spec_(spec) {}

    multi_option_handle &help(std::string_view text) {
        if (spec_ != nullptr) {
            spec_->help = std::string(text);
        }
        return *this;
    }

    multi_option_handle &required(bool value = true) {
        if (spec_ != nullptr) {
            spec_->required = value;
        }
        return *this;
    }

    multi_option_handle &value_name(std::string_view text) {
        if (spec_ != nullptr) {
            spec_->value_name = std::string(text);
        }
        return *this;
    }

    multi_option_handle &check(validator_fn<T> fn, std::string_view message) {
        if (spec_ != nullptr) {
            spec_->validator_message = std::string(message);
            spec_->validator = [fn = std::move(fn)](const std::any &value_any) {
                auto values = std::any_cast<const std::vector<T>>(&value_any);
                if (values == nullptr) {
                    return false;
                }
                for (const auto &value : *values) {
                    if (!fn(value)) {
                        return false;
                    }
                }
                return true;
            };
        }
        return *this;
    }

  private:
    detail::option_spec *spec_{nullptr};
};

class flag_handle {
  public:
    explicit flag_handle(detail::option_spec *spec = nullptr) : spec_(spec) {}

    flag_handle &help(std::string_view text) {
        if (spec_ != nullptr) {
            spec_->help = std::string(text);
        }
        return *this;
    }

  private:
    detail::option_spec *spec_{nullptr};
};

class positional_handle {
  public:
    explicit positional_handle(detail::option_spec *spec = nullptr) : spec_(spec) {}

    positional_handle &help(std::string_view text) {
        if (spec_ != nullptr) {
            spec_->help = std::string(text);
        }
        return *this;
    }

    positional_handle &required(bool value = true) {
        if (spec_ != nullptr) {
            spec_->required = value;
        }
        return *this;
    }

  private:
    detail::option_spec *spec_{nullptr};
};

} // namespace clargs

#endif // OPTION_HPP_271C32B6E13B7144
