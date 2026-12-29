#!/bin/bash

#!/bin/bash

TS_DEFINE_H="${TARGET_STAGING_INC=}/ts_defines.h"
LIB_STATIC="${TARGET_STAGING_LIB}/libmpi.a"
LIB_DYNAMIC="${TARGET_STAGING_LIB}/libmpi.so"

function gen_chip_pid() {
    MACRO_NAME=$(echo "$TARGET_CHIP" | tr 'a-z' 'A-Z')
    FORMATTED_NAME=$(echo "$MACRO_NAME" | sed -E 's/([0-9])([A-Z])/\1_\2/g')
    HEX_VALUE=$(grep -E "^#define ${FORMATTED_NAME}[[:space:]]+0x[0-9A-Fa-f]+" "$TS_DEFINE_H" | awk '{print $3}')
    echo "TARGET_CHIP=$TARGET_CHIP  MACRO_NAME=$MACRO_NAME HEX_VALUE=$HEX_VALUE"

    modify_dynamic_lib
    modify_static_lib
}

function modify_dynamic_lib() {
    if [ ! -f "$LIB_DYNAMIC" ]; then
        echo "warning file：$LIB_DYNAMIC not exist" >&2
        return
    fi

    rm -rf temp.bin
    PADDED_HEX=$(printf "%016s" "$HEX_VALUE" | tr ' ' '0')
    echo -n "$PADDED_HEX" | \
    sed -E 's/(..)(..)(..)(..)(..)(..)(..)(..)/\8\7\6\5\4\3\2\1/' | \
    xxd -r -p > temp.bin
    ${CROSS_COMPILE}objcopy --update-section .tx_chip_pid_section=temp.bin $LIB_DYNAMIC
    echo "update $LIB_DYNAMIC  tx_chip_pid  $HEX_VALUE"
    rm -rf temp.bin
}

function modify_static_lib() {
    if [ ! -f "$LIB_STATIC" ]; then
        echo "warning file：$LIB_STATIC not exist" >&2
        return
    fi
    TEMP_DIR=$(mktemp -d)
    cp "$LIB_STATIC" "$TEMP_DIR"
    pushd "$TEMP_DIR" > /dev/null

    ${CROSS_COMPILE}ar x $(basename "$LIB_STATIC")
    TARGET_OBJ=$(grep -a '\.tx_chip_pid_section' *.o | awk -F: '{print $1}' | uniq | xargs -I{} basename {} .o)

    for obj in $TARGET_OBJ; do
        SECTION_OFFSET=$(${CROSS_COMPILE}readelf -S -W "_mpi_sys.c.o" | awk '/.tx_chip_pid_section/ {print "0x"$6}')
        if [ -z "$SECTION_OFFSET" ]; then
            echo "error：target file $obj.o can not found .tx_chip_pid_section"
            continue
        fi
        rm -rf temp.bin
        PADDED_HEX=$(printf "%016s" "$HEX_VALUE" | tr ' ' '0')
        echo -n "$PADDED_HEX" | \
        sed -E 's/(..)(..)(..)(..)(..)(..)(..)(..)/\8\7\6\5\4\3\2\1/' | \
        xxd -r -p > temp.bin
        dd if=temp.bin of="$obj.o" bs=1 seek=$((SECTION_OFFSET)) conv=notrunc
        rm -rf temp.bin
    done

    ${CROSS_COMPILE}ar rcs "$LIB_STATIC" *.o
    popd > /dev/null
    cp "$TEMP_DIR/$(basename "$LIB_STATIC")" ./
    rm -rf "$TEMP_DIR"
    echo "update $LIB_STATIC tx_chip_pid $HEX_VALUE"
}
