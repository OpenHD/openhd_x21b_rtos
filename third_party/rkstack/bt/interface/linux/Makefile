CFLAGS := -Wall -g
CFLAGS += $(RK_BT_APP_CFG)
CFLAGS += -I../../bluetooth/include

LIB_DIR := ../../bluetooth/lib
LIB_NAME := rkstack_bt
LIB_FILE := $(LIB_DIR)/lib$(LIB_NAME).a


all: rk_hciattach

OBJS := hciattach_rk.o crt0.o

rk_hciattach: $(OBJS)
	$(CC) -o $@ $^ -L$(LIB_DIR) -l$(LIB_NAME) -lsbc  -lasound -lm -nostartfiles -T rk_bt_link.ld -Wl,-Map=rkstack_bt.map
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) rk_hciattach