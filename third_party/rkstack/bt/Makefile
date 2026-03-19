CC ?= $(RK_APP_CROSS)-gcc
AR ?= $(RK_APP_CROSS)-ar
RM := rm -f
KDIR := mkdir -p
FIND := find
GREP := grep

CWD := $(shell pwd)
RK_BT_CONFIG ?= $(CWD)/bluetooth/include/cfg/rk_bt_config.h
export RK_BT_CONFIG

RK_BT_INCLUDE_DIR := $(CWD)/bluetooth/include
RK_BT_KERNEL_INCLUDE_DIR := $(CWD)/bluetooth/include/porting/linux/kernel
RK_BT_MBEDTLS_INCLUDE := $(CWD)/bluetooth/third_party/mbedtls/include
RK_BT_SBC_INCLUDE := $(CWD)/third_party/sbc

RK_BT_CFLAGS = -O2 -Wall -ffunction-sections -fdata-sections
RK_BT_CFLAGS += -DRK_BT_IN_LINUX
RK_BT_CFLAGS += -Wno-format -Wno-unused-function -Wno-pointer-sign -Wno-unused-but-set-variable -Wno-format-zero-length
RK_BT_CFLAGS += -Wno-unused-result -Wno-incompatible-pointer-types -Wno-unused-variable -Wno-stringop-truncation -Wno-pointer-to-int-cast
export RK_BT_INCLUDE_DIR
export RK_BT_KERNEL_INCLUDE_DIR
export RK_BT_MBEDTLS_INCLUDE
export RK_BT_SBC_INCLUDE
export RK_BT_CFLAGS

RK_BT_APP_CFG = -DRT_RK_BT_UART=\"/dev/ttyS4\"
RK_BT_APP_CFG += -DRT_RK_BT_SETTING_BASE=\"/data\"
RK_BT_APP_CFG += -DRT_RK_BT_MAC_BASE=\"/etc/bluetooth\"
RK_BT_APP_CFG += -DRT_RK_BT_FW_BASE=\"/usr/lib/firmware\"
export RK_BT_APP_CFG

ifndef RK_BT_VERBOSE
RK_BT_QUIET = @
RK_BT_ECHO_COMPILE = echo "GCC $$(patsubst $(BASE_DIR)%,%,$$<)...";
else
RK_BT_QUIET =
RK_BT_ECHO_COMPILE =
endif
export RK_BT_QUIET
export RK_BT_ECHO_COMPILE

SUBDIRS := bluetooth
SUBDIRS += third_party
SUBDIRS += interface

all: rkstack

rkstack:
	@echo "[RKSTACK] Building subdirectories..."
	@for dir in $(SUBDIRS); do \
		echo "  Building $$dir..."; \
		$(MAKE) -C $$dir || exit -1; \
	done
	@echo "[RKSTACK] Subdirectory build complete"

clean:
	@echo "[RKSTACK] Cleaning subdirectories..."
	@for dir in $(SUBDIRS); do \
		echo "  Cleaning $$dir..."; \
		$(MAKE) -C $$dir clean; \
	done
	@echo "[RKSTACK] Subdirectory cleanup complete"

.PHONY: all clean
