# LEVIATHAN — convenience Makefile wrapping the CMake build
.PHONY: all build test clean ci fmt tidy

all: build
	@cmake --build build --parallel 4

build:
	@cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

test: all
	@ctest --test-dir build --output-on-failure
	@./build/lv_core

clean:
	@rm -rf build

ci: test

fmt:
	@clang-format -i $$(find . -name '*.c' -not -path './build/*' -not -path './.git/*') $$(find include -name '*.h') 2>/dev/null || echo "clang-format not installed"

tidy:
	@clang-tidy $$(find . -name '*.c' -not -path './build/*' -not -path './.git/*') -- -Iinclude -Inetwork -Inetwork/transports 2>/dev/null | head -50 || true
