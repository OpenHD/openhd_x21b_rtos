CC ?= $(RK_APP_CROSS)-gcc
AR ?= $(RK_APP_CROSS)-ar
RM ?= rm -f
MKDIR ?= mkdir -p
GREP ?= grep
FIND ?= find

CWD := $(shell pwd)
TARGET_LIB := libsbc.a

SRC_DIR := $(CWD)
SRCS := $(shell $(FIND) $(SRC_DIR) -name '*.c')
INCLUDES := -I$(CWD)

CFLAGS := $(RK_BT_CFLAGS) -include $(RK_BT_CONFIG)
LDFLAGS := -Wl,--gc-sections

is_defined = $(if $(shell $(GREP) -q -E "^\#define[[:space:]]+$(1)\b" $(RK_BT_CONFIG) && echo 1),1,)

OBJS := $(SRCS:.c=.o)

all: $(TARGET_LIB)

$(TARGET_LIB): $(OBJS)
	@echo "[libsbc] Building $@"
	@$(AR) rcs $@ $^
	@echo "[libsbc] SBC codec library built with $(words $(SRCS)) source files"

$(SRC_DIR)/%.o: $(SRC_DIR)/%.c
	$(RK_BT_QUIET) $(RK_BT_ECHO_COMPILE) $(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	@$(RM) $(OBJS) $(TARGET_LIB)
	@echo "[libsbc] Build cleaned"

.PHONY: all clean
