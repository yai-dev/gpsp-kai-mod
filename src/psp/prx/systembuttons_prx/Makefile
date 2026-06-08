TARGET = SystemButtons
OBJS = main.o sceCtrl_driver_371.o
PSP_FW_VERSION = 150

PROJECT_ROOT = ../../../..
GENERATED_DIR ?= $(PROJECT_ROOT)/build/generated
PRX_OUT_DIR ?= $(PROJECT_ROOT)/build/prx

INCDIR =
CFLAGS = -O2 -G0 -Wall
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)

BUILD_PRX = 1
PRX_EXPORTS = $(TARGET).exp

PSP_FW_VERSION=300

USE_KERNEL_LIBC=1
USE_KERNEL_LIBS=1

LIBDIR =
LDFLAGS = -nostartfiles
LIBS = -lpspsdk

PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

all:
	psp-build-exports -s $(PRX_EXPORTS)
	@mkdir -p $(GENERATED_DIR) $(PRX_OUT_DIR)
	@cp $(TARGET).prx $(PRX_OUT_DIR)/
	@cp $(TARGET).S $(GENERATED_DIR)/
	@cp $(TARGET).h $(GENERATED_DIR)/
	@rm -f $(TARGET).prx
	@rm -f $(TARGET).S
	@rm -f *.o
	@rm -f *.elf
