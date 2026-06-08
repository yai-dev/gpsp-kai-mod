# -x assembler-with-cpp
# gpSP makefile
# Gilead Kutnick - Exophase

PROJECT_ROOT := $(CURDIR)

BUILD_DIR     := $(PROJECT_ROOT)/build
GENERATED_DIR := $(BUILD_DIR)/generated
PRX_OUT_DIR   := $(BUILD_DIR)/prx
PSP_BUILD_DIR := $(BUILD_DIR)/psp
DIST_DIR      := $(PROJECT_ROOT)/dist

PSP_MAKE_DIR  := $(PROJECT_ROOT)/src/psp
PRX_DIR       := $(PSP_MAKE_DIR)/prx

PACKAGE_CFG_DIR     := $(PROJECT_ROOT)/config/runtime/cfg
PACKAGE_FONT_DIR    := $(PROJECT_ROOT)/assets/runtime/font
PACKAGE_ASSET_FILES := $(PROJECT_ROOT)/config/runtime/game_config.txt

.PHONY: all clean eboot main package package-assets package_assets prx \
        dvemgr dvemgr_clean homehookprx homehookprx_clean main_clean \
        systembuttons_prx systembuttons_prx_clean version-bump

all: package

clean: systembuttons_prx_clean dvemgr_clean homehookprx_clean main_clean
	rm -rf $(BUILD_DIR) $(DIST_DIR)

version-bump:
	@count=$$(sed -n 's/^BUILD_COUNT[[:space:]]*=[[:space:]]*//p' $(PROJECT_ROOT)/VERSION); \
	count=$$((count + 1)); \
	printf 'BUILD_COUNT = %s\n' "$$count" > $(PROJECT_ROOT)/VERSION

prx: systembuttons_prx dvemgr homehookprx

eboot main: prx
	$(MAKE) version-bump
	@mkdir -p $(DIST_DIR)
	$(MAKE) -C $(PSP_MAKE_DIR) \
		PROJECT_ROOT=$(PROJECT_ROOT) \
		BUILD_OUT_DIR=$(PSP_BUILD_DIR) \
		GENERATED_DIR=$(GENERATED_DIR) \
		PRX_OUT_DIR=$(PRX_OUT_DIR) \
		DIST_DIR=$(DIST_DIR)

package: eboot package-assets

package-assets package_assets:
	@mkdir -p $(DIST_DIR)
	rm -rf $(DIST_DIR)/cfg $(DIST_DIR)/font
	cp -R $(PACKAGE_CFG_DIR) $(DIST_DIR)/cfg
	cp -R $(PACKAGE_FONT_DIR) $(DIST_DIR)/font
	cp $(PACKAGE_ASSET_FILES) $(DIST_DIR)/

systembuttons_prx:
	$(MAKE) -C $(PRX_DIR)/systembuttons_prx \
		PROJECT_ROOT=$(PROJECT_ROOT) \
		GENERATED_DIR=$(GENERATED_DIR) \
		PRX_OUT_DIR=$(PRX_OUT_DIR)

dvemgr:
	$(MAKE) -C $(PRX_DIR)/dvemgr \
		PROJECT_ROOT=$(PROJECT_ROOT) \
		PRX_OUT_DIR=$(PRX_OUT_DIR)

homehookprx:
	$(MAKE) -C $(PRX_DIR)/homehookprx \
		PROJECT_ROOT=$(PROJECT_ROOT) \
		GENERATED_DIR=$(GENERATED_DIR) \
		PRX_OUT_DIR=$(PRX_OUT_DIR)

systembuttons_prx_clean:
	$(MAKE) -C $(PRX_DIR)/systembuttons_prx clean

dvemgr_clean:
	$(MAKE) -C $(PRX_DIR)/dvemgr clean

homehookprx_clean:
	$(MAKE) -C $(PRX_DIR)/homehookprx clean

main_clean:
	$(MAKE) -C $(PSP_MAKE_DIR) clean \
		PROJECT_ROOT=$(PROJECT_ROOT) \
		BUILD_OUT_DIR=$(PSP_BUILD_DIR) \
		GENERATED_DIR=$(GENERATED_DIR) \
		PRX_OUT_DIR=$(PRX_OUT_DIR) \
		DIST_DIR=$(DIST_DIR)
