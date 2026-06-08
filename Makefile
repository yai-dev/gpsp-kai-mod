# -x assembler-with-cpp
# gpSP makefile
# Gilead Kutnick - Exophase

# Global definitions

BUILD_DIR     := build
GENERATED_DIR := $(BUILD_DIR)/generated
PRX_OUT_DIR   := $(BUILD_DIR)/prx
DIST_DIR      := obj
PACKAGE_ASSET_DIRS := cfg font
PACKAGE_ASSET_FILES := game_config.txt

.PHONY: all clean main main_clean package package_assets dvemgr dvemgr_clean \
        homehookprx homehookprx_clean systembuttons_prx systembuttons_prx_clean

all: package

clean: systembuttons_prx_clean dvemgr_clean homehookprx_clean main_clean
	rm -rf $(BUILD_DIR) $(DIST_DIR)

dvemgr:
	$(MAKE) -C ./prx/dvemgr PRX_OUT_DIR=../../$(PRX_OUT_DIR)

main: systembuttons_prx dvemgr homehookprx
	@mkdir -p $(DIST_DIR)
	@count=$$(sed -n 's/^BUILD_COUNT=[[:space:]]*//p' build_count.inc); \
	count=$$((count + 1)); \
	printf 'BUILD_COUNT= %s\n' "$$count" > build_count.inc
	$(MAKE) -C ./gpsp GENERATED_DIR=../$(GENERATED_DIR) PRX_OUT_DIR=../$(PRX_OUT_DIR) DIST_DIR=../$(DIST_DIR)

package: main
	$(MAKE) package_assets

package_assets:
	@mkdir -p $(DIST_DIR)
	rm -rf $(addprefix $(DIST_DIR)/,$(PACKAGE_ASSET_DIRS))
	cp -R $(PACKAGE_ASSET_DIRS) $(DIST_DIR)/
	cp $(PACKAGE_ASSET_FILES) $(DIST_DIR)/

homehookprx:
	$(MAKE) -C ./prx/homehookprx GENERATED_DIR=../../$(GENERATED_DIR) PRX_OUT_DIR=../../$(PRX_OUT_DIR)

systembuttons_prx:
	$(MAKE) -C ./prx/systembuttons_prx GENERATED_DIR=../../$(GENERATED_DIR) PRX_OUT_DIR=../../$(PRX_OUT_DIR)

dvemgr_clean:
	$(MAKE) -C ./prx/dvemgr clean

main_clean:
	$(MAKE) -C ./gpsp clean

homehookprx_clean:
	$(MAKE) -C ./prx/homehookprx clean

systembuttons_prx_clean:
	$(MAKE) -C ./prx/systembuttons_prx clean
	
