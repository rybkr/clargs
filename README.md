# clargs

`clargs` is a small, header-first C++17 command line argument parsing library.

## Goals

- Small reusable library surface
- Declarative builder API
- Pull-based parse results
- Explicit error returns
- One-level subcommands in v1
- Easy vendoring and CMake packaging

## Non-goals for v1

- Config file integration
- Shell completion
- Rich terminal styling
- Recursive subcommand trees

## Current scope

The current implementation supports:

- Long options: `--port 8080`, `--port=8080`
- Short options: `-p 8080`
- Bundled short flags: `-vvv`
- Positional arguments
- `--` to terminate option parsing
- Required arguments and default values
- Repeated options via `multi_option(...)`
- One-level subcommands
- Built-in `--help` and parser-level `--version`
- Pull-based typed access to parsed results

Current non-goals:

- Recursive subcommand trees
- Config file/env integration
- Shell completion
- Rich terminal formatting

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

## Result access

- `result.has("id")`
- `result.count("id")`
- `result.get<T>("id")`
- `result.get_if<T>("id")`
- `result.get_all<T>("id")`
- `result.get_all_if<T>("id")`
- `result.selected_command()`
- `result.subcommand_result()`

`get()` and `get_all()` throw with a library-specific message when the key is missing or the requested type does not match the stored type.

## Error model

Parsing returns `expected<parse_result, parse_error>`.

- `help_requested` carries formatted help text in `parse_error.message`
- `version_requested` carries the version string in `parse_error.message`
- Other errors provide a structured `error_code`, a human-readable message, and the offending token when applicable

## Build

With CMake installed:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

The library installs a `clargs::clargs` target and exports package config files for `find_package(clargs CONFIG)`.

## Project notes

- [ROADMAP.md](./ROADMAP.md) captures what is intentionally deferred past v1.
- [CHANGELOG.md](./CHANGELOG.md) summarizes notable user-facing progress.
