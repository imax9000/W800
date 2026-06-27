PLATFORMS := $(shell jq --raw-output '.pebble.targetPlatforms[]' package.json)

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


define run_tmpl
run_$(1):
	pebble clean; PEBBLE_EMULATOR=$(1) pebble build --debug -- --debug
	pebble kill && pebble wipe && PEBBLE_EMULATOR=$(1) pebble install --throttle 2 --logs
endef

$(foreach p,$(PLATFORMS),$(eval $(call run_tmpl,$(p))))
