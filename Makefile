.DEFAULT: build
.PHONY: build
build:
	@pebble clean; pebble build --debug -- --debug

.PHONY: run
run:
	@pebble kill && pebble wipe && pebble install --throttle 2 --logs

.PHONY: fmt
fmt:
	@clang-format -i src/c/**
