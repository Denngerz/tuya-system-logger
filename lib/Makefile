SDK_DIR   = $(CURDIR)/tuya-iot-core-sdk
SDK_BUILD = $(SDK_DIR)/build
SDK_SO    = $(SDK_BUILD)/lib/liblink_core.so
PATCH     = $(abspath ../patches/0001-build-shared-libs.patch)

.PHONY: all clean

all: $(SDK_SO)

$(SDK_SO):
		@test -f $(SDK_DIR)/CMakeLists.txt || { echo "Tuya SDK not found, run: git submodule update --init"; exit 1; }
		git -C $(SDK_DIR) apply --reverse --check $(PATCH) 2>/dev/null || git -C $(SDK_DIR) apply $(PATCH)
		cmake -S $(SDK_DIR) -B $(SDK_BUILD)
		$(MAKE) -C $(SDK_BUILD)

clean:
		$(RM) -r $(SDK_BUILD)
