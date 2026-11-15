BUILD_DIR=build
include $(N64_INST)/include/n64.mk

src = hotload.c
assets_png = $(wildcard assets/*.png)
assets_txt = $(wildcard assets/*.txt)

assets_conv = $(addprefix filesystem/,$(notdir $(assets_png:%.png=%.sprite))) \
              $(addprefix filesystem/,$(notdir $(assets_txt)))

MKSPRITE_FLAGS ?=

all: hotload.z64

# Rebuild only the files in filesystem/, without touching the ROM.
# UNFLoader (-dfs filesystem) picks up the changes and sends them to the game.
assets: $(assets_conv)

filesystem/%.sprite: assets/%.png
	@mkdir -p $(dir $@)
	@echo "    [SPRITE] $@"
	$(N64_MKSPRITE) $(MKSPRITE_FLAGS) -o filesystem "$<"

filesystem/%.txt: assets/%.txt
	@mkdir -p $(dir $@)
	@echo "    [COPY] $@"
	cp "$<" "$@"

$(BUILD_DIR)/hotload.dfs: $(assets_conv)
$(BUILD_DIR)/hotload.elf: $(src:%.c=$(BUILD_DIR)/%.o)

hotload.z64: N64_ROM_TITLE="DFS Hot Reload"
hotload.z64: $(BUILD_DIR)/hotload.dfs

clean:
	rm -rf $(BUILD_DIR) filesystem hotload.z64

-include $(wildcard $(BUILD_DIR)/*.d)

.PHONY: all assets clean
