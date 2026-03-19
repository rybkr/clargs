# Roadmap

## v1

Shipped scope:

- Flags, single-value options, repeated options, and positional arguments
- One-level subcommands
- Built-in `--help`
- Parser-level `--version`
- Required arguments, default values, and per-value validators
- CMake build/install/export support

## Deferred

- Recursive subcommand trees
- Config file integration
- Environment variable binding
- Shell completion
- Rich terminal styling
- Cross-argument validation hooks

## Likely v2 topics

- Cleaner typed storage than `std::any`
- More configurable help formatting
- Better command aliasing and dispatch ergonomics
- Consumer-package integration tests in CI
