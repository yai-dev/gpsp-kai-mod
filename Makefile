# -x assembler-with-cpp
# gpSP makefile
# Gilead Kutnick - Exophase

# Global definitions

BUILD_DIR     := build
GENERATED_DIR := $(BUILD_DIR)/generated
PRX_OUT_DIR   := $(BUILD_DIR)/prx
PSP_BUILD_DIR := $(BUILD_DIR)/psp
DIST_DIR      := dist
PSP_MAKE_DIR  := src/psp
PRX_DIR       := $(PSP_MAKE_DIR)/prx
PACKAGE_CFG_DIR := config/runtime/cfg
PACKAGE_FONT_DIR := assets/runtime/font
PACKAGE_ASSET_FILES := config/runtime/game_config.txt

.PHONY: all clean main main_clean package package_assets dvemgr dvemgr_clean \
        homehookprx homehookprx_clean systembuttons_prx systembuttons_prx_clean

all: package

clean: systembuttons_prx_clean dvemgr_clean homehookprx_clean main_clean
	rm -rf $(BUILD_DIR) $(DIST_DIR)

dvemgr:
	$(MAKE) -C ./$(PRX_DIR)/dvemgr PRX_OUT_DIR=../../../../$(PRX_OUT_DIR)

main: systembuttons_prx dvemgr homehookprx
	@mkdir -p $(DIST_DIR)
	@count=$$(sed -n 's/^BUILD_COUNT[[:space:]]*=[[:space:]]*//p' VERSION); \
	count=$$((count + 1)); \
	printf 'BUILD_COUNT = %s\n' "$$count" > VERSION
	$(MAKE) -C ./$(PSP_MAKE_DIR) BUILD_OUT_DIR=../../$(PSP_BUILD_DIR) GENERATED_DIR=../../$(GENERATED_DIR) PRX_OUT_DIR=../../$(PRX_OUT_DIR) DIST_DIR=../../$(DIST_DIR)

package: main
	$(MAKE) package_assets

package_assets:
	@mkdir -p $(DIST_DIR)
	rm -rf $(DIST_DIR)/cfg $(DIST_DIR)/font
	cp -R $(PACKAGE_CFG_DIR) $(DIST_DIR)/cfg
	cp -R $(PACKAGE_FONT_DIR) $(DIST_DIR)/font
	cp $(PACKAGE_ASSET_FILES) $(DIST_DIR)/

homehookprx:
	$(MAKE) -C ./$(PRX_DIR)/homehookprx GENERATED_DIR=../../../../$(GENERATED_DIR) PRX_OUT_DIR=../../../../$(PRX_OUT_DIR)

systembuttons_prx:
	$(MAKE) -C ./$(PRX_DIR)/systembuttons_prx GENERATED_DIR=../../../../$(GENERATED_DIR) PRX_OUT_DIR=../../../../$(PRX_OUT_DIR)

dvemgr_clean:
	$(MAKE) -C ./$(PRX_DIR)/dvemgr clean

main_clean:
	$(MAKE) -C ./$(PSP_MAKE_DIR) clean

homehookprx_clean:
	$(MAKE) -C ./$(PRX_DIR)/homehookprx clean

systembuttons_prx_clean:
	$(MAKE) -C ./$(PRX_DIR)/systembuttons_prx clean
	
