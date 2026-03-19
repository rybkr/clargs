# clargs

`clargs` is a small C++17 command-line parser with a builder-style API, typed results, and explicit parse errors.

## What it does

- Long and short options: `--port 8080`, `--port=8080`, `-p 8080`
- Bundled short flags: `-vvv`
- Positional arguments
- `--` to stop option parsing
- Required values and defaults
- Repeated options with `multi_option(...)`
- One-level subcommands
- Built-in `--help` and parser-level `--version`

## What it does not do

- Recursive subcommand trees
- Config file or env integration
- Shell completion
- Terminal styling

## Example

```cpp
#include "clargs/clargs.hpp"

int main(int argc, char **argv) {
    clargs::parser parser("demo");
    parser.description("Demo CLI");
    parser.version("0.1.0");
    parser.flag("verbose", "--verbose", 'v').help("Enable verbose logging");
    parser.option<int>("port", "--port", 'p').value_name("port").default_value(8080);
    parser.positional<std::string>("input").required();

    auto result = parser.parse(argc, argv);
    if (!result) {
        if (result.error().code == clargs::error_code::help_requested ||
            result.error().code == clargs::error_code::version_requested) {
            return 0;
        }
        return 1;
    }

    const auto &args = result.value();
    auto verbose_count = args.count("verbose");
    auto port = args.get<int>("port");
    auto input = args.get<std::string>("input");
    (void)verbose_count;
    (void)port;
    (void)input;
}
```

## Result model

Parsing returns `expected<parse_result, parse_error>`.

- `result.has("id")`
- `result.count("id")`
- `result.get<T>("id")`
- `result.get_if<T>("id")`
- `result.get_all<T>("id")`
- `result.get_all_if<T>("id")`
- `result.selected_command()`
- `result.subcommand_result()`

`help_requested` and `version_requested` return formatted output in `parse_error.message`. Other failures return a structured `error_code`, a readable message, and the offending token when available.

## Build

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## Use from CMake

Installed package:

```cmake
find_package(clargs CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE clargs::clargs)
```

Vendored checkout:

```cmake
add_subdirectory(external/clargs)
target_link_libraries(your_target PRIVATE clargs::clargs)
```

If you vendor it, copy the repo into your tree and disable extras if you do not want them:

```cmake
set(CLARGS_BUILD_TESTS OFF)
set(CLARGS_BUILD_EXAMPLES OFF)
add_subdirectory(external/clargs)
```

The public entry point is:

```cpp
#include "clargs/clargs.hpp"
```
