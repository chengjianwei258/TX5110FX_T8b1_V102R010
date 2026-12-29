#!/bin/bash

PATCH_FILE=$1
APPLY_DIR=$2

if [ ! -d "$PATCH_FILE" ]; then
    echo "补丁文件 $PATCH_FILE 不存在！"
    exit 1
fi

if [ ! -d "$APPLY_DIR" ]; then
    echo "基线文件 $APPLY_DIR 不存在！"
    exit 1
fi

# 检查 rdiffdir 是否安装
if ! command -v rdiffdir &> /dev/null; then
    echo "rdiffdir 工具不存在。请先安装 rdiffdir。"
    echo "安装命令:sudo apt-get install rdiff-backup"
    echo "install command:sudo apt install duplicity"
    exit 1
fi

# 检查 diff 是否安装
if ! command -v diff &> /dev/null; then
    echo "diff 工具不存在。请先安装 diff。"
    echo "install command:sudo apt install diffutils"
    exit 1
fi

echo "base=$APPLY_DIR patch=$PATCH_FILE"

FIRST_PATCH=$PATCH_FILE/first.patch
SECOND_PATCH=$PATCH_FILE/second.patch

if [ -f "$SECOND_PATCH" ]; then
    rdiffdir patch "$APPLY_DIR" "$SECOND_PATCH"
fi

if [ -f "$FIRST_PATCH" ]; then
    cd $APPLY_DIR
    patch --verbose -p10 < ../$FIRST_PATCH > log.txt
    cd -
fi

echo "补丁文件已应用到：$APPLY_DIR"
