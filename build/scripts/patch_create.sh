#!/bin/bash

BASELINE_DIR=$1
TARGET_DIR=$2
PATCH_FILE=$3_patch
# 检查输入目录是否存在
if [ ! -d "$BASELINE_DIR" ]; then
    echo "basedir $BASELINE_DIR 不存在！"
    exit 1
fi

if [ ! -d "$TARGET_DIR" ]; then
    echo "targetdir $TARGET_DIR 不存在！"
    exit 1
fi

# 检查 rdiffdir 是否安装
if ! command -v rdiffdir &> /dev/null; then
    echo "rdiffdir 工具不存在。请先安装 rdiffdir。"
    echo "install command:sudo apt install rdiff-backup"
    echo "install command:sudo apt install duplicity"
exit 1
fi

# 检查 diff 是否安装
if ! command -v diff &> /dev/null; then
    echo "diff 工具不存在。请先安装 diff。"
    echo "install command:sudo apt install diffutils"
    exit 1
fi

if [ ! -d $PATCH_FILE ]; then
    mkdir $PATCH_FILE
fi

echo "base=$BASELINE_DIR target=$TARGET_DIR patch=$PATCH_FILE"
echo "diff src begin"
mkdir $BASELINE_DIR/diff_file
mkdir $TARGET_DIR/diff_file
mv $BASELINE_DIR/kernel $BASELINE_DIR/diff_file/.
mv $BASELINE_DIR/uboot $BASELINE_DIR/diff_file/.
mv $BASELINE_DIR/apps $BASELINE_DIR/diff_file/.

mv $TARGET_DIR/kernel $TARGET_DIR/diff_file/.
mv $TARGET_DIR/uboot $TARGET_DIR/diff_file/.
mv $TARGET_DIR/apps $TARGET_DIR/diff_file/.
diff -aurN  --exclude="include-prefixes" $BASELINE_DIR/diff_file $TARGET_DIR/diff_file > $PATCH_FILE/first.patch
echo "diff src end"

echo "remove kernel uboot apps after src diff"
rm -rf $TARGET_DIR/diff_file/
rm -rf $BASELINE_DIR/diff_file/
# 生成 diff 数据
echo "rdiff bin begin"
rdiffdir signature "$BASELINE_DIR" "$BASELINE_DIR.sig"
rdiffdir delta "$BASELINE_DIR.sig" "$TARGET_DIR" $PATCH_FILE/second.patch

# 清理中间文件
rm "$BASELINE_DIR.sig"

tar -zcvf $PATCH_FILE.tar.gz $PATCH_FILE
rm -rf $PATCH_FILE
echo "rdiff bin end"

echo "Patch file has been generated:$PATCH_FILE"
