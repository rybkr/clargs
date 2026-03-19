.DEFAULT_GOAL := help

BUILD_DIR ?= build
CMAKE ?= cmake
CTEST ?= ctest

.PHONY: help configure build rebuild test install clean distclean

help: ## Show this help message.
	@awk 'BEGIN {FS = ":.*## "; printf "Usage: make <target>\n\nTargets:\n"} /^[a-zA-Z0-9_.-]+:.*## / {printf "  %-10s %s\n", $$1, $$2}' $(MAKEFILE_LIST)

configure: ## Configure the project with CMake.
	$(CMAKE) -S . -B $(BUILD_DIR)

build: configure ## Build the project.
	$(CMAKE) --build $(BUILD_DIR)

rebuild: clean build ## Rebuild from a clean build directory.

test: build ## Build and run tests.
	$(CTEST) --test-dir $(BUILD_DIR) --output-on-failure

install: build ## Build and install the library.
	$(CMAKE) --install $(BUILD_DIR)

clean: ## Remove build outputs from the build directory.
	$(CMAKE) --build $(BUILD_DIR) --target clean

distclean: ## Remove the entire build directory.
	rm -rf $(BUILD_DIR)

format: ## Auto-format the source code
	git ls-files | grep -E '\.[ch](pp)?$$' | xargs clang-format -i
