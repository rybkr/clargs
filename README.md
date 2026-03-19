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

## Status

This repository is currently at the init-commit scaffold stage. The build, headers, package metadata, example, and smoke test are in place. The real parser core still needs to be implemented.

## Sketch

```cpp
#include "clargs/clargs.hpp"

int main(int argc, char** argv) {
  clargs::parser parser("demo");
  parser.flag("verbose", "--verbose", 'v');
  parser.option<int>("port", "--port", 'p').required();

  auto result = parser.parse(argc, argv);
  if (!result) {
    return 1;
  }
}
```
