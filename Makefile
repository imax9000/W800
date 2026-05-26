.DEFAULT: build
.PHONY: build
build:
	@pebble build

.PHONY: fmt
fmt:
	@clang-format -i src/c/**
