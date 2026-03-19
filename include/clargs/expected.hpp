#ifndef EXPECTED_HPP_7F7C90402E07403B
#define EXPECTED_HPP_7F7C90402E07403B

#include <utility>
#include <variant>

namespace clargs {

template <typename T, typename E> class expected {
  public:
    expected(const T &value) : storage_(value) {}
    expected(T &&value) : storage_(std::move(value)) {}
    expected(const E &error) : storage_(error) {}
    expected(E &&error) : storage_(std::move(error)) {}

    [[nodiscard]] bool has_value() const noexcept { return std::holds_alternative<T>(storage_); }

    [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }

    [[nodiscard]] T &value() & { return std::get<T>(storage_); }
    [[nodiscard]] const T &value() const & { return std::get<T>(storage_); }
    [[nodiscard]] T &&value() && { return std::get<T>(std::move(storage_)); }

    [[nodiscard]] E &error() & { return std::get<E>(storage_); }
    [[nodiscard]] const E &error() const & { return std::get<E>(storage_); }
    [[nodiscard]] E &&error() && { return std::get<E>(std::move(storage_)); }

  private:
    std::variant<T, E> storage_;
};

} // namespace clargs

#endif // EXPECTED_HPP_7F7C90402E07403B
