#include "clargs/result.hpp"

#include <utility>

namespace clargs {

bool parse_result::has(std::string_view id) const {
    auto key = std::string(id);
    return values_.find(key) != values_.end() || multi_values_.find(key) != multi_values_.end() ||
           counts_.find(key) != counts_.end();
}

std::size_t parse_result::count(std::string_view id) const {
    auto it = counts_.find(std::string(id));
    return it == counts_.end() ? 0U : it->second;
}

std::string_view parse_result::selected_command() const noexcept { return selected_command_; }

const parse_result *parse_result::subcommand_result() const noexcept { return subcommand_.get(); }

bool parse_result::contains_value(std::string_view id) const { return values_.find(std::string(id)) != values_.end(); }

bool parse_result::contains_multi_value(std::string_view id) const {
    return multi_values_.find(std::string(id)) != multi_values_.end();
}

const std::any *parse_result::find_value_any(std::string_view id) const {
    auto it = values_.find(std::string(id));
    return it == values_.end() ? nullptr : &it->second;
}

void parse_result::increment_count(std::string_view id) { ++counts_[std::string(id)]; }

void parse_result::set_value(std::string id, std::any value) { values_[std::move(id)] = std::move(value); }

std::any &parse_result::multi_value_slot(std::string_view id) { return multi_values_[std::string(id)]; }

void parse_result::set_selected_command(std::string name) { selected_command_ = std::move(name); }

void parse_result::set_subcommand_result(parse_result result) {
    subcommand_ = std::make_shared<parse_result>(std::move(result));
}

void parse_result::merge_from(const parse_result &other) {
    for (const auto &[id, count] : other.counts_) {
        counts_[id] = count;
    }
    for (const auto &[id, value] : other.values_) {
        values_[id] = value;
    }
    for (const auto &[id, value] : other.multi_values_) {
        multi_values_[id] = value;
    }
}

} // namespace clargs
