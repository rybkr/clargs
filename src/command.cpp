#include "clargs/command.hpp"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace clargs {

namespace {

using option_map = std::unordered_map<std::string_view, const detail::option_spec *>;
using short_option_map = std::unordered_map<char, const detail::option_spec *>;

parse_error make_error(error_code code, std::string message, std::string_view token = {}) {
    return parse_error{code, std::move(message), std::string(token)};
}

std::string quoted(std::string_view value) { return "'" + std::string(value) + "'"; }

std::vector<const detail::option_spec *> inherited_option_specs(const command &command_def) {
    std::vector<const detail::option_spec *> specs{};
    std::vector<const command *> lineage{};
    for (auto current = command_def.parent(); current != nullptr; current = current->parent()) {
        lineage.push_back(current);
    }
    std::reverse(lineage.begin(), lineage.end());
    for (const auto *ancestor : lineage) {
        for (const auto &spec : ancestor->state().options) {
            if (spec.kind_value != detail::option_spec::kind::positional) {
                specs.push_back(&spec);
            }
        }
    }
    return specs;
}

std::string option_help_text(const detail::option_spec &spec) {
    std::string help = spec.help;
    if (spec.required) {
        if (!help.empty()) {
            help += " ";
        }
        help += "(required)";
    }
    return help;
}

std::string positional_label(const detail::option_spec &spec) {
    return spec.required ? "<" + spec.id + ">" : "[" + spec.id + "]";
}

std::string option_label(const detail::option_spec &spec) {
    std::string label{};
    if (spec.short_name.has_value()) {
        label += "-";
        label.push_back(*spec.short_name);
    }
    if (!spec.long_name.empty()) {
        if (!label.empty()) {
            label += ", ";
        }
        label += spec.long_name;
    }
    if (spec.kind_value == detail::option_spec::kind::option ||
        spec.kind_value == detail::option_spec::kind::multi_option) {
        label += " <";
        label += spec.value_name.empty() ? "value" : spec.value_name;
        label += ">";
    }
    return label;
}

void append_section_line(std::ostringstream &out, std::string_view label, std::string_view help_text) {
    out << "  " << label;
    if (!help_text.empty()) {
        out << '\t' << help_text;
    }
    out << '\n';
}

std::string format_help(const command &command_def, std::string_view command_path) {
    std::ostringstream out;
    const auto inherited_options = inherited_option_specs(command_def);

    if (!command_def.state().description.empty()) {
        out << command_def.state().description << "\n\n";
    }

    out << "Usage: " << command_path;
    if (!command_def.state().options.empty() || !inherited_options.empty() || command_def.help_flag_enabled() ||
        !command_def.version_text().empty()) {
        out << " [options]";
    }

    for (const auto &spec : command_def.state().options) {
        if (spec.kind_value == detail::option_spec::kind::positional) {
            out << ' ' << positional_label(spec);
        }
    }

    if (!command_def.subcommands().empty()) {
        out << " <command>";
    }
    out << '\n';

    if (command_def.help_flag_enabled()) {
        out << "\nOptions:\n";
        append_section_line(out, "-h, --help", "Show this help message");
    }

    bool emitted_option_header = command_def.help_flag_enabled();
    if (!command_def.version_text().empty()) {
        if (!emitted_option_header) {
            out << "\nOptions:\n";
            emitted_option_header = true;
        }
        append_section_line(out, "--version", "Show version information");
    }
    for (const auto *spec : inherited_options) {
        if (!emitted_option_header) {
            out << "\nOptions:\n";
            emitted_option_header = true;
        }
        append_section_line(out, option_label(*spec), option_help_text(*spec));
    }
    for (const auto &spec : command_def.state().options) {
        if (spec.kind_value == detail::option_spec::kind::positional) {
            continue;
        }
        if (!emitted_option_header) {
            out << "\nOptions:\n";
            emitted_option_header = true;
        }
        append_section_line(out, option_label(spec), option_help_text(spec));
    }

    bool emitted_positional_header = false;
    for (const auto &spec : command_def.state().options) {
        if (spec.kind_value != detail::option_spec::kind::positional) {
            continue;
        }
        if (!emitted_positional_header) {
            out << "\nPositional Arguments:\n";
            emitted_positional_header = true;
        }
        append_section_line(out, spec.id, spec.help);
    }

    if (!command_def.subcommands().empty()) {
        out << "\nSubcommands:\n";
        for (const auto &subcommand : command_def.subcommands()) {
            append_section_line(out, subcommand->state().name, subcommand->state().description);
        }
    }

    return out.str();
}

const command *match_subcommand(const std::vector<std::unique_ptr<command>> &subcommands, std::string_view name) {
    for (const auto &subcommand : subcommands) {
        if (subcommand != nullptr && subcommand->state().name == name) {
            return subcommand.get();
        }
    }
    return nullptr;
}

expected<std::monostate, parse_error> validate_configuration(const command &command_def) {
    bool has_positional = false;
    option_map long_names{};
    short_option_map short_names{};
    std::unordered_map<std::string_view, const detail::option_spec *> ids{};
    std::unordered_map<std::string_view, const command *> subcommand_names{};

    for (const auto &spec : command_def.state().options) {
        if (spec.id.empty()) {
            return make_error(error_code::invalid_configuration, "option id must not be empty");
        }
        if (spec.required && spec.has_default) {
            return make_error(error_code::invalid_configuration,
                              "argument " + quoted(spec.id) + " cannot be required and have a default value", spec.id);
        }

        if (!ids.emplace(spec.id, &spec).second) {
            return make_error(error_code::invalid_configuration, "duplicate argument id " + quoted(spec.id), spec.id);
        }

        if (spec.kind_value == detail::option_spec::kind::positional) {
            if (!spec.long_name.empty() || spec.short_name.has_value()) {
                return make_error(error_code::invalid_configuration,
                                  "positional argument " + quoted(spec.id) + " cannot have short or long option names",
                                  spec.id);
            }
            has_positional = true;
            continue;
        }

        if (spec.long_name.empty() && !spec.short_name.has_value()) {
            return make_error(error_code::invalid_configuration,
                              "argument " + quoted(spec.id) + " must declare at least one short or long name", spec.id);
        }
        if (!spec.long_name.empty() &&
            (spec.long_name.size() < 3 || spec.long_name.rfind("--", 0) != 0 || spec.long_name == "--")) {
            return make_error(error_code::invalid_configuration,
                              "argument " + quoted(spec.id) + " has an invalid long name " + quoted(spec.long_name),
                              spec.id);
        }
        if (spec.short_name.has_value() && *spec.short_name == '-') {
            return make_error(error_code::invalid_configuration,
                              "argument " + quoted(spec.id) + " has an invalid short name '-'", spec.id);
        }
        if (command_def.help_flag_enabled()) {
            if (spec.long_name == "--help" || spec.short_name == 'h') {
                return make_error(error_code::invalid_configuration,
                                  "argument " + quoted(spec.id) + " conflicts with the built-in help flag", spec.id);
            }
        }

        if (!spec.long_name.empty() && !long_names.emplace(spec.long_name, &spec).second) {
            return make_error(error_code::invalid_configuration, "duplicate long option " + quoted(spec.long_name),
                              spec.long_name);
        }

        if (spec.short_name.has_value() && !short_names.emplace(*spec.short_name, &spec).second) {
            return make_error(error_code::invalid_configuration,
                              "duplicate short option " + quoted(std::string(1, *spec.short_name)),
                              std::string(1, *spec.short_name));
        }
    }

    if (has_positional && !command_def.subcommands().empty()) {
        return make_error(error_code::invalid_configuration,
                          "positionals and subcommands cannot be declared on the same command");
    }

    for (const auto &subcommand : command_def.subcommands()) {
        if (subcommand == nullptr || subcommand->state().name.empty()) {
            return make_error(error_code::invalid_configuration, "subcommands must have a non-empty name");
        }
        if (!subcommand_names.emplace(subcommand->state().name, subcommand.get()).second) {
            return make_error(error_code::invalid_configuration,
                              "duplicate subcommand name " + quoted(subcommand->state().name),
                              subcommand->state().name);
        }
    }

    return std::monostate{};
}

expected<std::string_view, parse_error> consume_value(std::string_view token, int argc, const char *const *argv,
                                                      int &index, std::string_view attached) {
    if (!attached.empty()) {
        return attached;
    }

    if (index + 1 >= argc || argv[index + 1] == nullptr) {
        return make_error(error_code::missing_value, "missing value for option " + quoted(token), token);
    }

    ++index;
    return std::string_view(argv[index]);
}

expected<std::monostate, parse_error> validate_value(const detail::option_spec &spec, const std::any &value,
                                                     std::string_view token) {
    if (spec.validator && !spec.validator(value)) {
        auto message = spec.validator_message.empty() ? "validation failed" : spec.validator_message;
        return make_error(error_code::invalid_value, "invalid value for " + quoted(spec.id) + ": " + message, token);
    }
    return std::monostate{};
}

expected<std::monostate, parse_error> store_option_value(parse_result &result, const detail::option_spec &spec,
                                                         std::string_view raw_value, std::string_view token) {
    if (!spec.converter) {
        return make_error(error_code::invalid_configuration, "argument " + quoted(spec.id) + " is missing a converter",
                          spec.id);
    }

    auto converted = spec.converter(raw_value);
    if (!converted) {
        auto error = converted.error();
        if (error.token.empty()) {
            error.token = std::string(token);
        }
        if (error.message.empty()) {
            error.message = "invalid value for " + quoted(spec.id);
        }
        return error;
    }

    auto validated = validate_value(spec, converted.value(), token);
    if (!validated) {
        return validated.error();
    }

    if (spec.kind_value == detail::option_spec::kind::multi_option) {
        auto &bucket = result.multi_value_slot(spec.id);
        if (!spec.append_value) {
            return make_error(error_code::invalid_configuration,
                              "multi option " + quoted(spec.id) + " is missing an append function", spec.id);
        }
        spec.append_value(bucket, std::move(converted.value()));
    } else {
        if (result.contains_value(spec.id)) {
            return make_error(error_code::duplicate_option, "duplicate option " + quoted(token), token);
        }
        result.set_value(spec.id, std::move(converted.value()));
    }

    result.increment_count(spec.id);
    return std::monostate{};
}

expected<std::monostate, parse_error> apply_flag(parse_result &result, const detail::option_spec &spec,
                                                 std::string_view token) {
    if (spec.kind_value != detail::option_spec::kind::flag) {
        return make_error(error_code::invalid_configuration, "internal flag dispatch error", token);
    }

    result.increment_count(spec.id);
    result.set_value(spec.id, true);
    return std::monostate{};
}

std::vector<const detail::option_spec *> positional_specs(const command &command_def) {
    std::vector<const detail::option_spec *> specs{};
    for (const auto &spec : command_def.state().options) {
        if (spec.kind_value == detail::option_spec::kind::positional) {
            specs.push_back(&spec);
        }
    }
    return specs;
}

expected<std::monostate, parse_error> finalize_result(const command &command_def, parse_result &result) {
    for (const auto &spec : command_def.state().options) {
        const bool present =
            result.contains_value(spec.id) || result.contains_multi_value(spec.id) || result.count(spec.id) > 0;

        if (!present && spec.has_default) {
            result.set_value(spec.id, spec.default_value);
        }

        if (spec.required && !present && !spec.has_default) {
            return make_error(error_code::missing_required, "missing required argument " + quoted(spec.id), spec.id);
        }

        if (spec.has_default) {
            if (const std::any *value = result.find_value_any(spec.id)) {
                auto validated = validate_value(spec, *value, spec.id);
                if (!validated) {
                    return validated.error();
                }
            }
        }
    }

    return std::monostate{};
}

expected<parse_result, parse_error> parse_impl(const command &command_def, int argc, const char *const *argv,
                                               std::string command_path) {
    auto config = validate_configuration(command_def);
    if (!config) {
        return config.error();
    }

    if (argc < 0) {
        return make_error(error_code::invalid_configuration, "argc must be non-negative");
    }

    if (command_path.empty()) {
        command_path = command_def.display_name(argv);
    }

    parse_result result{};
    option_map long_names{};
    short_option_map short_names{};
    for (const auto &spec : command_def.state().options) {
        if (spec.kind_value == detail::option_spec::kind::positional) {
            continue;
        }
        if (!spec.long_name.empty()) {
            long_names.emplace(spec.long_name, &spec);
        }
        if (spec.short_name.has_value()) {
            short_names.emplace(*spec.short_name, &spec);
        }
    }

    auto positionals = positional_specs(command_def);
    std::size_t positional_index = 0;
    bool parse_options = true;

    for (int i = 1; i < argc; ++i) {
        if (argv == nullptr || argv[i] == nullptr) {
            return make_error(error_code::invalid_configuration, "argv contains a null entry");
        }

        std::string_view token(argv[i]);

        if (parse_options && command_def.help_flag_enabled() && (token == "--help" || token == "-h")) {
            return make_error(error_code::help_requested, format_help(command_def, command_path), token);
        }

        if (parse_options && !command_def.version_text().empty() && token == "--version") {
            return make_error(error_code::version_requested, std::string(command_def.version_text()), token);
        }

        if (parse_options && token == "--") {
            parse_options = false;
            continue;
        }

        if (parse_options && !command_def.subcommands().empty()) {
            if (const command *subcommand = match_subcommand(command_def.subcommands(), token)) {
                result.set_selected_command(std::string(token));
                auto sub_path = command_path;
                sub_path += " ";
                sub_path += token;
                auto sub_result = parse_impl(*subcommand, argc - i, argv + i, std::move(sub_path));
                if (!sub_result) {
                    return sub_result.error();
                }
                sub_result.value().merge_from(result);
                result.set_subcommand_result(std::move(sub_result.value()));
                return result;
            }
        }

        if (parse_options && token.size() > 2 && token.rfind("--", 0) == 0) {
            auto equal = token.find('=');
            auto option_name = token.substr(0, equal);
            auto it = long_names.find(option_name);
            if (it == long_names.end()) {
                return make_error(error_code::unknown_option, "unknown option " + quoted(token), token);
            }

            const auto &spec = *it->second;
            if (spec.kind_value == detail::option_spec::kind::flag) {
                if (equal != std::string_view::npos) {
                    return make_error(error_code::unexpected_argument,
                                      "flag " + quoted(option_name) + " does not accept a value", token);
                }
                auto applied = apply_flag(result, spec, token);
                if (!applied) {
                    return applied.error();
                }
                continue;
            }

            auto value = consume_value(token, argc, argv, i,
                                       equal == std::string_view::npos ? std::string_view{} : token.substr(equal + 1));
            if (!value) {
                return value.error();
            }
            auto stored = store_option_value(result, spec, value.value(), token);
            if (!stored) {
                return stored.error();
            }
            continue;
        }

        if (parse_options && token.size() > 1 && token.front() == '-') {
            for (std::size_t offset = 1; offset < token.size(); ++offset) {
                const char short_name = token[offset];
                auto it = short_names.find(short_name);
                if (it == short_names.end()) {
                    return make_error(error_code::unknown_option,
                                      "unknown option " + quoted(std::string("-") + short_name),
                                      std::string("-") + short_name);
                }

                const auto &spec = *it->second;
                if (spec.kind_value == detail::option_spec::kind::flag) {
                    auto applied = apply_flag(result, spec, token.substr(0, offset + 1));
                    if (!applied) {
                        return applied.error();
                    }
                    continue;
                }

                auto attached = token.substr(offset + 1);
                auto value = consume_value(token, argc, argv, i, attached);
                if (!value) {
                    return value.error();
                }
                auto stored = store_option_value(result, spec, value.value(), token);
                if (!stored) {
                    return stored.error();
                }
                break;
            }
            continue;
        }

        if (positional_index >= positionals.size()) {
            if (parse_options && !command_def.subcommands().empty()) {
                return make_error(error_code::unknown_command, "unknown command " + quoted(token), token);
            }
            return make_error(error_code::unexpected_argument, "unexpected positional argument " + quoted(token),
                              token);
        }

        const auto &spec = *positionals[positional_index++];
        auto stored = store_option_value(result, spec, token, token);
        if (!stored) {
            return stored.error();
        }
    }

    auto finalized = finalize_result(command_def, result);
    if (!finalized) {
        return finalized.error();
    }

    return result;
}

} // namespace

command::command() = default;

command::command(std::string_view name) { state_.name = std::string(name); }

command::~command() = default;

std::string command::display_name(const char *const *argv) const {
    if (!state_.name.empty()) {
        return state_.name;
    }
    if (argv != nullptr && argv[0] != nullptr && std::string_view(argv[0]).size() > 0) {
        return std::string(argv[0]);
    }
    return "program";
}

std::string_view command::version_text() const noexcept { return {}; }

command &command::description(std::string_view text) {
    state_.description = std::string(text);
    return *this;
}

void command::propagate_help_flag(bool enabled) noexcept {
    set_help_flag_enabled(enabled);
    for (auto &subcommand : subcommands_) {
        if (subcommand != nullptr) {
            subcommand->propagate_help_flag(enabled);
        }
    }
}

flag_handle command::flag(std::string_view id, std::string_view long_name, std::optional<char> short_name) {
    detail::option_spec spec{};
    spec.kind_value = detail::option_spec::kind::flag;
    spec.id = std::string(id);
    spec.long_name = std::string(long_name);
    spec.short_name = short_name;
    return flag_handle(&add_option(std::move(spec)));
}

command &command::add_command(std::string_view name, std::string_view help_text) {
    auto child = std::make_unique<command>(name);
    child->description(help_text);
    child->set_help_flag_enabled(help_flag_enabled());
    child->parent_ = this;
    subcommands_.push_back(std::move(child));
    return *subcommands_.back();
}

expected<parse_result, parse_error> command::parse(int argc, char **argv) const {
    return parse(argc, const_cast<const char *const *>(argv));
}

expected<parse_result, parse_error> command::parse(int argc, const char *const *argv) const {
    return parse_impl(*this, argc, argv, {});
}

detail::option_spec &command::add_option(detail::option_spec spec) {
    state_.options.push_back(std::move(spec));
    return state_.options.back();
}

} // namespace clargs
