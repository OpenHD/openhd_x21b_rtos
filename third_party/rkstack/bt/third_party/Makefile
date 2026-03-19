CC ?= $(RK_APP_CROSS)-gcc
AR ?= $(RK_APP_CROSS)-ar
RM := rm -f
MKDIR := mkdir -p
FIND := find
GREP := grep

CWD := $(shell pwd)

SUBDIRS := $(shell $(FIND) $(CWD) -mindepth 2 -maxdepth 2 -name Makefile -exec dirname {} \; | sort | uniq)

all: third_party_app

third_party_app:
	@echo "[THIRD_PARTY] Building subdirectories..."
	@for dir in $(SUBDIRS); do \
		echo "  Building $$dir..."; \
		$(MAKE) -C $$dir || exit -1; \
	done
	@echo "[THIRD_PARTY] Subdirectory build complete"

clean:
	@echo "[THIRD_PARTY] Cleaning subdirectories..."
	@for dir in $(SUBDIRS); do \
		echo "  Cleaning $$dir..."; \
		$(MAKE) -C $$dir clean; \
	done
	@echo "[THIRD_PARTY] Subdirectory cleanup complete"

.PHONY: all clean
