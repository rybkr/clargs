#ifndef RESULT_HPP_495AE905B390B7ED
#define RESULT_HPP_495AE905B390B7ED

#include <any>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace clargs {

class parse_result {
  public:
    parse_result() = default;

    [[nodiscard]] bool has(std::string_view id) const;
    [[nodiscard]] std::size_t count(std::string_view id) const;

    template <typename T> [[nodiscard]] const T &get(std::string_view id) const;

    template <typename T> [[nodiscard]] const T *get_if(std::string_view id) const;

    template <typename T> [[nodiscard]] const std::vector<T> &get_all(std::string_view id) const;

    [[nodiscard]] std::string_view selected_command() const noexcept;
    [[nodiscard]] const parse_result *subcommand_result() const noexcept;

    [[nodiscard]] bool contains_value(std::string_view id) const;
    [[nodiscard]] bool contains_multi_value(std::string_view id) const;
    [[nodiscard]] const std::any *find_value_any(std::string_view id) const;
    void increment_count(std::string_view id);
    void set_value(std::string id, std::any value);
    std::any &multi_value_slot(std::string_view id);
    void set_selected_command(std::string name);
    void set_subcommand_result(parse_result result);

  private:
    friend class command;
    friend class parser;

    std::unordered_map<std::string, std::size_t> counts_{};
    std::unordered_map<std::string, std::any> values_{};
    std::unordered_map<std::string, std::any> multi_values_{};
    std::string selected_command_{};
    std::shared_ptr<parse_result> subcommand_{};
};

template <typename T> const T &parse_result::get(std::string_view id) const {
    return std::any_cast<const T &>(values_.at(std::string(id)));
}

template <typename T> const T *parse_result::get_if(std::string_view id) const {
    auto it = values_.find(std::string(id));
    if (it == values_.end()) {
        return nullptr;
    }
    return std::any_cast<T>(&it->second);
}

template <typename T> const std::vector<T> &parse_result::get_all(std::string_view id) const {
    return std::any_cast<const std::vector<T> &>(multi_values_.at(std::string(id)));
}

} // namespace clargs

#endif // RESULT_HPP_495AE905B390B7ED
