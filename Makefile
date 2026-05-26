.DEFAULT: build
.PHONY: build
build: patch-sdk
	@pebble build

.PHONY: fmt
fmt:
	@clang-format -i src/c/**

.PHONY: patch-sdk

PLATFORMS:=$(shell jq --raw-output '.pebble.targetPlatforms[]' package.json)

define patch_platform
patch-sdk::
	@cd $$$$(pebble sdk include-path $(1)) && ( fgrep -qs '#undef alloca' pebble_warn_unsupported_functions.h || patch < $(PWD)/sdk_patch.diff )

endef

$(foreach p,$(PLATFORMS),$(eval $(call patch_platform,$(p))))
