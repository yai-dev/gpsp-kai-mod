TARGET = dvemgr
OBJS = main.o exports.o

PROJECT_ROOT ?= ../../../..
PRX_OUT_DIR ?= $(PROJECT_ROOT)/build/prx

INCDIR = ../include
CFLAGS = -O2 -Os -G0 -Wall -fshort-wchar -fno-pic -mno-check-zero-division 
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)

PSP_FW_VERSION=300

BUILD_PRX = 1
PRX_EXPORTS = exports.exp

USE_KERNEL_LIBC = 1
USE_KERNEL_LIBS = 1


LIBDIR = ./lib
LIBS = -lpspimpose_driver -lpspdve_driver -lpsphprm_driver

PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build_prx.mak

all:
	@mkdir -p $(PRX_OUT_DIR)
	@cp $(TARGET).prx $(PRX_OUT_DIR)/
	@rm -f $(TARGET).prx
	@rm -f $(TARGET).elf
	@rm -f exports.c
	@rm -f *.o

