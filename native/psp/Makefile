# PyPSP PSP port build.  The host CLI supplies BUILD and APP_CONTENT.
PSPDEV ?= $(shell psp-config --pspdev-path)
PSPSDK ?= $(shell psp-config --pspsdk-path)
TOP := $(abspath ../../third_party/micropython)
CROSS_COMPILE ?= psp-
BUILD ?= build
APP_CONTENT ?= $(BUILD)/app_content.c
PROG = pypsp.elf
# Keep symbols until the explicit packaging strip; MicroPython's PROG rule
# otherwise strips the ELF before psp-fixup-imports can process it.
STRIP =
PSP_EBOOT_TITLE ?= PyPSP Application
PSP_EBOOT_VERSION ?= 01.00
PSP_FW_VERSION ?= 600
ifeq ($(PSP_LARGE_MEMORY),1)
PYPSP_MEMSIZE = 1
else
PYPSP_MEMSIZE = 0
endif

include $(TOP)/py/mkenv.mk
STRIP =

QSTR_DEFS = qstrdefsport.h
MICROPY_ROM_TEXT_COMPRESSION ?= 0
MICROPY_USE_COMPILER_PLUGIN ?= none
include $(TOP)/py/py.mk

INC += -I. -I$(TOP) -I$(BUILD) -I$(PSPDEV)/psp/include -I$(PSPSDK)/include
CFLAGS += $(INC)
CFLAGS += -std=c99 -Wall -Wextra -Wno-unused-parameter -Os -DNDEBUG
CFLAGS += -D_PSP_FW_VERSION=$(PSP_FW_VERSION)
CFLAGS += -ffunction-sections -fdata-sections
LDFLAGS += -Wl,-zmax-page-size=128
# Keep the PSPSDK libraries in the same order as build.mak.  psp-gcc adds
# its user/kernel support libraries after LIBS; adding them here as well can
# leave import stubs out of order and break psp-fixup-imports.
LIBS = -L$(PSPDEV)/psp/lib -L$(PSPSDK)/lib -lm \
	-lpspgu -lpspdebug -lpspdisplay -lpspge -lpspctrl -lpspaudio

SRC_C = main.c hal.c bindings.c graphics.c input.c assets.c storage.c audio.c \
	shared/runtime/pyexec.c shared/readline/readline.c \
	shared/libc/printf.c shared/libc/string0.c
SRC_QSTR += $(SRC_C)
OBJ += $(PY_CORE_O)
OBJ += $(addprefix $(BUILD)/,$(SRC_C:.c=.o))
OBJ += $(BUILD)/app_content.o $(BUILD)/font.o

BIN_TO_C ?= $(PYTHON) ../../tools/bin_to_c.py
MKSFOEX ?= mksfoex
PACK_PBP ?= pack-pbp
PSP_STRIP ?= psp-strip
FIXUP_IMPORTS ?= psp-fixup-imports

all: $(BUILD)/EBOOT.PBP

$(BUILD)/font.o: font.raw
	$(BIN_TO_C) $< $(BUILD)/font.c pypsp_font_start
	$(CC) $(CFLAGS) -c -o $@ $(BUILD)/font.c

$(BUILD)/EBOOT.PBP: $(BUILD)/$(PROG)
	$(FIXUP_IMPORTS) $(BUILD)/$(PROG)
	$(PSP_STRIP) $(BUILD)/$(PROG) -o $(BUILD)/pypsp_strip.elf
	$(MKSFOEX) -d MEMSIZE=$(PYPSP_MEMSIZE) -s VERSION='$(PSP_EBOOT_VERSION)' -s CATEGORY=game '$(PSP_EBOOT_TITLE)' $(BUILD)/PARAM.SFO
	$(PACK_PBP) $@ $(BUILD)/PARAM.SFO NULL NULL NULL NULL NULL $(BUILD)/pypsp_strip.elf NULL
	@echo "Created $@"

include $(TOP)/py/mkrules.mk

$(BUILD)/app_content.o: $(APP_CONTENT)
	$(call compile_c)

.PHONY: clean-pypsp
clean-pypsp:
	$(RM) -rf $(BUILD)
