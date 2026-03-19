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

void parse_result::set_selected_command(std::string name) { selected_command_ = std::move(name); }

} // namespace clargs
