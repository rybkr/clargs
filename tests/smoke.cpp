#include <cstdlib>

#include "clargs/clargs.hpp"

int main() {
    clargs::parser parser("smoke");
    parser.description("Smoke test parser");
    parser.flag("verbose", "--verbose", 'v');

    const char *argv[] = {"smoke"};
    auto result = parser.parse(1, argv);
    if (!result) {
        return EXIT_FAILURE;
    }

    return result.value().selected_command().empty() ? EXIT_SUCCESS : EXIT_FAILURE;
}
