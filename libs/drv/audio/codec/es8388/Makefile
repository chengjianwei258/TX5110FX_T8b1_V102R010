TARGET := ts_extern_codec
FW_SRC := ./es8388.c
FW_SRC_OBJ := $(FW_SRC:.c=.o)

obj-m += $(TARGET).o
$(TARGET)-objs += $(FW_SRC_OBJ)
LDFLAGS_MODULE += --build-id=none
ccflags-y += -fmacro-prefix-map=$(PWD)=. 
ccflags-y += -fdebug-prefix-map=$(PWD)=.

default:
	+make -C $(TARGET_KERNEL_DIR) M=$(PWD) modules
clean:
	+make -C $(TARGET_KERNEL_DIR) M=$(PWD) clean
