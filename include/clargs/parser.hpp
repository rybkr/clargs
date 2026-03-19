#ifndef PARSER_HPP_BCF87153D5071394
#define PARSER_HPP_BCF87153D5071394

#include <string>
#include <string_view>

#include "clargs/command.hpp"

namespace clargs {

class parser final : public command {
  public:
    explicit parser(std::string_view program_name = {});

    parser &version(std::string_view text);
    parser &allow_help_flag(bool enabled = true);

    [[nodiscard]] std::string_view program_name() const noexcept;
    [[nodiscard]] std::string_view version_text() const noexcept;
    [[nodiscard]] bool help_flag_enabled() const noexcept;

  private:
    std::string program_name_{};
    std::string version_{};
    bool allow_help_flag_{true};
};

} // namespace clargs

#endif // PARSER_HPP_BCF87153D5071394
