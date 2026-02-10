# c64kit top-level Makefile

TOOLCHAIN = bun run toolchain/src/cli.ts

.PHONY: build run test clean setup

# Build the current project or specify a path
build:
	$(TOOLCHAIN) build $(ARGS)

# Build and run in VICE
run:
	$(TOOLCHAIN) run $(ARGS)

# Run test suite
test:
	bun test toolchain/

# Build hello world example
hello:
	$(TOOLCHAIN) build examples/hello_world

# Build and run hello world
hello-run:
	$(TOOLCHAIN) run examples/hello_world

# Clean build artifacts
clean:
	rm -rf build/
	rm -rf examples/*/build/

# Install llvm-mos toolchain (macOS arm64)
setup:
	@if [ ! -d "tools/llvm-mos" ]; then \
		echo "Downloading llvm-mos SDK v22.7.0..."; \
		mkdir -p tools; \
		cd /tmp && gh release download v22.7.0 --repo llvm-mos/llvm-mos-sdk --pattern "llvm-mos-macos.tar.xz" --clobber; \
		xattr -d com.apple.quarantine /tmp/llvm-mos-macos.tar.xz 2>/dev/null || true; \
		cd $(CURDIR)/tools && tar xf /tmp/llvm-mos-macos.tar.xz; \
		echo "llvm-mos installed to tools/llvm-mos/"; \
	else \
		echo "llvm-mos already installed."; \
	fi
