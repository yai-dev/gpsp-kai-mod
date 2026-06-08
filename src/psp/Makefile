# -x assembler-with-cpp
# gpSP makefile
# Gilead Kutnick - Exophase

# Global definitions

PROJECT_ROOT ?= ../..

include $(PROJECT_ROOT)/config/build.mk
include $(PROJECT_ROOT)/VERSION

PSPSDK          = ${shell psp-config --pspsdk-path}
PREFIX          = ${shell psp-config --psp-prefix}

BUILD_OUT_DIR  ?= $(PROJECT_ROOT)/build/psp
GENERATED_DIR  ?= $(PROJECT_ROOT)/build/generated
PRX_OUT_DIR    ?= $(PROJECT_ROOT)/build/prx
DIST_DIR       ?= $(PROJECT_ROOT)/dist
SRC_DIR        ?= $(PROJECT_ROOT)/src
INCLUDE_DIR    ?= $(PROJECT_ROOT)/include
PRX_SOURCE_DIR ?= $(CURDIR)/prx

PSP_EBOOT_ICON  = $(PROJECT_ROOT)/assets/eboot/up_gbsp_kai_logo01_trim.png
#PSP_EBOOT_ICON  = $(PROJECT_ROOT)/assets/eboot/icon1.png
# Keep this disabled because the text does not render correctly.
PSP_EBOOT_PIC1  = $(PROJECT_ROOT)/assets/eboot/up_gbsp_kai_launch01_s.png
#PSP_EBOOT_PIC1  = $(PROJECT_ROOT)/assets/eboot/pic1.png

OBJ_NAMES       = main.o cpu_common.o cpu_asm.o cpu_c.o video.o memory.o sound.o input.o gu.o
OBJ_NAMES      += gui.o zip.o cheats.o mips_stub.o fbm_print.o bios.o draw.o video_setting.o
OBJ_NAMES      += pspDveManager.o homehook.o unicode.o

ifeq ($(USE_ADHOC), 1)
OBJ_NAMES      += adhoc.o
endif

OBJS            = $(addprefix $(BUILD_OUT_DIR)/,$(OBJ_NAMES))

TARGET          = $(BUILD_OUT_DIR)/UO_gpSP_kai

PSP_FW_VERSION=300
VERSION_MODE = user

ifeq ($(TEST_MODE), 1)
VERSION_RELEASE = test
endif

VERSION_OPT = ${VERSION_RELEASE} ${VERSION_BUILD}

PSP_EBOOT_TITLE = UO gpSP kai ${VERSION_MAJOR}.${VERSION_MINOR} ${VERSION_OPT} Build ${BUILD_COUNT}

VPATH           += $(SRC_DIR) $(GENERATED_DIR)
CFLAGS          += -O3 -DPSP_BUILD -G0 -funsigned-char -fcommon
CFLAGS          += -Wall
#CFLAGS          += -W -Wno-sign-compare
#CFLAGS          += -Wshadow -Wbad-function-cast -Wconversion -Wstrict-prototypes -Wmissing-declarations -Wmissing-prototypes -Wstrict-prototypes -Wnested-externs -Wredundant-decls 
CFLAGS          +=  -funsigned-char -ffast-math -fforce-addr -fmerge-all-constants -funsafe-loop-optimizations

CFLAGS          += -DVERSION_MAJOR=${VERSION_MAJOR}
CFLAGS          += -DVERSION_MINOR=${VERSION_MINOR}
CFLAGS          += -DVERSION_BUILD=${VERSION_BUILD}
CFLAGS          += -DBUILD_COUNT=${BUILD_COUNT}

ifeq ($(TEST_MODE), 1)
CFLAGS          += -DTEST_MODE
endif

ifeq ($(USE_DEBUG), 1)
CFLAGS          += -DUSE_DEBUG
endif

ifeq ($(USE_ADHOC), 1)
CFLAGS          += -DUSE_ADHOC
endif

ifeq ($(USE_C_CORE), 1)
CFLAGS          += -DUSE_C_CORE
endif

ifeq ($(PSP_LARGE_MEMORY), 0)
CFLAGS          += -DUSE_EXT_MEM
endif

ASFLAGS         = ${CFLAGS}
PSP_EBOOT       = $(BUILD_OUT_DIR)/EBOOT.PBP
PSP_EBOOT_SFO   = $(BUILD_OUT_DIR)/PARAM.SFO
EXTRA_TARGETS   = $(PSP_EBOOT)
EXTRA_CLEAN    += UO_gpSP_kai.elf UO_gpSP_kai_strip.elf EBOOT.PBP PARAM.SFO $(OBJ_NAMES)

#LDFLAGS += -Wl,-Map gpSP.map

LIBS            += -lpspgu -lpsprtc -lpspaudio -lz -lpsppower -lpspkubridge -lpspgum -lpspsystemctrl_user -lm

ifeq ($(USE_ADHOC), 1)
LIBS            += -lpspnet -lpspwlan -lpspnet_adhoc -lpspnet_adhocctl -lpspnet_adhocmatching
endif

include ${PSPSDK}/lib/build.mak

HOMEHOOK_STUB = $(GENERATED_DIR)/homehook.S
HOMEHOOK_HEADER = $(GENERATED_DIR)/homehook.h
PRX_FILES = $(PRX_OUT_DIR)/SystemButtons.prx \
            $(PRX_OUT_DIR)/dvemgr.prx \
            $(PRX_OUT_DIR)/homehook.prx

EXTRA_CLEAN += $(PRX_FILES) $(HOMEHOOK_STUB) $(HOMEHOOK_HEADER)

CFLAGS += -I$(INCLUDE_DIR) -I$(GENERATED_DIR)

COMMON_FILE       = $(INCLUDE_DIR)/common.h \
                                 $(INCLUDE_DIR)/cpu.h \
                                 $(INCLUDE_DIR)/memory.h \
                                 $(INCLUDE_DIR)/video.h \
                                 $(INCLUDE_DIR)/gu.h \
                                 $(INCLUDE_DIR)/input.h \
                                 $(INCLUDE_DIR)/sound.h \
                                 $(INCLUDE_DIR)/main.h \
                                 $(INCLUDE_DIR)/gui.h \
                                 $(INCLUDE_DIR)/zip.h \
                                 $(INCLUDE_DIR)/cheats.h \
                                 $(INCLUDE_DIR)/unicode.h \
                                 $(INCLUDE_DIR)/dvemgr.h \
                                 $(HOMEHOOK_HEADER)

ifeq ($(USE_ADHOC), 1)
COMMON_FILE       += $(INCLUDE_DIR)/adhoc.h
endif

UI_COMMON_FILE  = $(INCLUDE_DIR)/fbm_print.h \
                                 $(INCLUDE_DIR)/draw.h \
                                 $(INCLUDE_DIR)/message.h

$(BUILD_OUT_DIR)/main.o			: ${COMMON_FILE} ${UI_COMMON_FILE} $(SRC_DIR)/main.c
$(BUILD_OUT_DIR)/cpu_common.o	: ${COMMON_FILE} $(SRC_DIR)/cpu_common.c
$(BUILD_OUT_DIR)/cpu_asm.o		: ${COMMON_FILE} $(SRC_DIR)/cpu_asm.c
$(BUILD_OUT_DIR)/cpu_c.o		: ${COMMON_FILE} $(SRC_DIR)/cpu_c.c
$(BUILD_OUT_DIR)/video.o		: ${COMMON_FILE} $(SRC_DIR)/video.c
$(BUILD_OUT_DIR)/gu.o			: ${COMMON_FILE} $(INCLUDE_DIR)/dvemgr.h $(SRC_DIR)/gu.c
$(BUILD_OUT_DIR)/memory.o		: ${COMMON_FILE} $(SRC_DIR)/memory.c
$(BUILD_OUT_DIR)/sound.o		: ${COMMON_FILE} $(SRC_DIR)/sound.c
$(BUILD_OUT_DIR)/input.o		: ${COMMON_FILE} ${UI_COMMON_FILE} $(SRC_DIR)/input.c
$(BUILD_OUT_DIR)/gui.o			: ${COMMON_FILE} ${UI_COMMON_FILE} $(SRC_DIR)/gui.c
$(BUILD_OUT_DIR)/zip.o			: ${COMMON_FILE} $(SRC_DIR)/zip.c
$(BUILD_OUT_DIR)/cheats.o		: ${COMMON_FILE} $(SRC_DIR)/cheats.c
$(BUILD_OUT_DIR)/mips_stub.o	: $(SRC_DIR)/mips_stub.S
$(BUILD_OUT_DIR)/fbm_print.o	: ${COMMON_FILE} ${UI_COMMON_FILE} $(SRC_DIR)/fbm_print.c
$(BUILD_OUT_DIR)/bios.o			: ${COMMON_FILE} $(SRC_DIR)/bios.c $(INCLUDE_DIR)/bios.h
$(BUILD_OUT_DIR)/draw.o			: ${COMMON_FILE} ${UI_COMMON_FILE} $(SRC_DIR)/draw.c $(INCLUDE_DIR)/draw.h
$(BUILD_OUT_DIR)/pspDveManager.o : $(SRC_DIR)/pspDveManager.S
$(BUILD_OUT_DIR)/video_setting.o	: ${COMMON_FILE} $(SRC_DIR)/video_setting.c
$(BUILD_OUT_DIR)/unicode.o		: ${COMMON_FILE} $(SRC_DIR)/unicode.c

ifeq ($(USE_ADHOC), 1)
$(BUILD_OUT_DIR)/adhoc.o		: ${COMMON_FILE} $(SRC_DIR)/adhoc.c $(INCLUDE_DIR)/adhoc.h
endif

$(BUILD_OUT_DIR):
	mkdir -p $@

$(OBJS) $(TARGET).elf $(PSP_EBOOT) $(PSP_EBOOT_SFO): | $(BUILD_OUT_DIR)

$(PRX_OUT_DIR)/SystemButtons.prx:
	$(MAKE) -C $(PRX_SOURCE_DIR)/systembuttons_prx \
		PROJECT_ROOT=$(abspath $(PROJECT_ROOT)) \
		GENERATED_DIR=$(abspath $(GENERATED_DIR)) \
		PRX_OUT_DIR=$(abspath $(PRX_OUT_DIR))

$(PRX_OUT_DIR)/dvemgr.prx:
	$(MAKE) -C $(PRX_SOURCE_DIR)/dvemgr \
		PROJECT_ROOT=$(abspath $(PROJECT_ROOT)) \
		PRX_OUT_DIR=$(abspath $(PRX_OUT_DIR))

$(PRX_OUT_DIR)/homehook.prx $(HOMEHOOK_STUB) $(HOMEHOOK_HEADER):
	$(MAKE) -C $(PRX_SOURCE_DIR)/homehookprx \
		PROJECT_ROOT=$(abspath $(PROJECT_ROOT)) \
		GENERATED_DIR=$(abspath $(GENERATED_DIR)) \
		PRX_OUT_DIR=$(abspath $(PRX_OUT_DIR))

$(BUILD_OUT_DIR)/homehook.o: $(HOMEHOOK_STUB) | $(BUILD_OUT_DIR)
	@echo Assembling $<...
	@$(CC) $(CDEFS) $(CFLAGS) -c $< -o$@

$(BUILD_OUT_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_OUT_DIR)
	@echo Compiling $<...
	@$(CC) $(CDEFS) $(CFLAGS) -c $< -o$@

$(BUILD_OUT_DIR)/%.o: $(SRC_DIR)/%.S | $(BUILD_OUT_DIR)
	@echo Assembling $<...
	@$(CC) $(CDEFS) $(CFLAGS) -c $< -o$@

$(BUILD_OUT_DIR)/%.o: $(GENERATED_DIR)/%.S | $(BUILD_OUT_DIR)
	@echo Assembling $<...
	@$(CC) $(CDEFS) $(CFLAGS) -c $< -o$@

$(BUILD_OUT_DIR)/%.o: $(SRC_DIR)/%.s | $(BUILD_OUT_DIR)
	@echo Assembling $<...
	@$(AS) $(ASDEFS) $(ASFLAGS) -c $< -o$@

%.a:
	@echo Archiving $@...
	@$(AR) -r $@ $^

all: $(PSP_EBOOT) $(PRX_FILES)
	mkdir -p $(DIST_DIR)
	cp $(PRX_FILES) $(DIST_DIR)/
	cp $(PSP_EBOOT) $(DIST_DIR)/
