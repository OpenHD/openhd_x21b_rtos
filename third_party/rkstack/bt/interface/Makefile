CC ?= $(RK_APP_CROSS)-gcc
AR ?= $(RK_APP_CROSS)-ar
RM := rm -f
MKDIR := mkdir -p
FIND := find
GREP := grep

CWD := $(shell pwd)

SUBDIRS := linux

all: interface

interface:
	@echo "[interface] Building subdirectories..."
	@for dir in $(SUBDIRS); do \
		echo "  Building $$dir..."; \
		$(MAKE) -C $$dir || exit -1; \
	done
	@echo "[interface] Subdirectory build complete"

clean:
	@echo "[interface] Cleaning subdirectories..."
	@for dir in $(SUBDIRS); do \
		echo "  Cleaning $$dir..."; \
		$(MAKE) -C $$dir clean; \
	done
	@echo "[interface] Subdirectory cleanup complete"

.PHONY: all clean
