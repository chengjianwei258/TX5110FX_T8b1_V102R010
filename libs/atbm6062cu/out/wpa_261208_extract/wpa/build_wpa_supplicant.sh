#!/usr/bin/env bash
# wpa_supplicant 2.10 交叉编译脚本（同时构建 wpa_cli）
# 功能：WPA2-PSK + PMF(802.11w) + 11ac/11ax，nl80211 驱动，控制接口
# 依赖 OpenSSL 1.1.1w / libnl 3.11.0，静态链接；优先复用本地源码和已构建库。
set -euo pipefail

# ---------------- 可配置项 ----------------
CROSS_COMPILE="${CROSS_COMPILE:-/home/lxin/work/work/gk7203/sdk/XMIPCLinuxV200R001C00SPC023/tools/linux/toolchains/arm-gcc12.2.0-linux-uclibceabi/bin/arm-gcc12.2.0-linux-uclibceabi-}"

WPA_VER="${WPA_VER:-2.10}"
LIBBNL_VER="${LIBBNL_VER:-3.11.0}"
OPENSSL_VER="${OPENSSL_VER:-1.1.1w}"

# OpenSSL 目标平台，ARM32 通用目标为 linux-armv4
OPENSSL_TARGET="${OPENSSL_TARGET:-linux-armv4}"
# libnl configure 的 host（完整工具链三元组含自定义 vendor，config.sub 可能不识别）
CONFIGURE_HOST="${CONFIGURE_HOST:-arm-linux}"

JOBS="${JOBS:-$(nproc 2>/dev/null || echo 4)}"
# 1=全静态链接（推荐，设备上只需 wpa_supplicant 单个文件）；0=仅依赖库静态、libc 动态
STATIC="${STATIC:-1}"

# ---------------- 目录 ----------------
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DL_DIR="$ROOT_DIR/dl"          # 源码压缩包，永不自动删除
BUILD_DIR="$ROOT_DIR/build"    # 解压/构建目录
OUT_DIR="$ROOT_DIR/out"
PREFIX="$OUT_DIR/sysroot"      # OpenSSL/libnl 安装前缀
BIN_DIR="$OUT_DIR/bin"         # 最终二进制输出目录

OPENSSL_MARKER="$PREFIX/.openssl-version"
LIBBNL_MARKER="$PREFIX/.libnl-version"

# ---------------- 工具函数 ----------------
log() { printf '\n[%s] %s\n' "$(date +%H:%M:%S)" "$*"; }
die() { echo "错误: $*" >&2; exit 1; }

usage() {
    cat <<EOF
用法: $0 [--clean]

  --clean   删除 build/ 和 out/ 后重新构建（保留 dl/ 中已下载的源码包）

可用环境变量覆盖: CROSS_COMPILE JOBS STATIC WPA_VER LIBBNL_VER OPENSSL_VER
                  OPENSSL_TARGET CONFIGURE_HOST
EOF
}

need_cmd() {
    command -v "$1" >/dev/null 2>&1 || die "缺少命令: $1"
}

fetch() {
    local dest="$1"
    shift
    local url

    if [ -f "$dest" ] && tar -tzf "$dest" >/dev/null 2>&1; then
        log "使用本地源码包: $(basename "$dest")"
        return 0
    fi
    rm -f "$dest" "$dest.part"

    for url in "$@"; do
        log "本地无可用源码包，下载 $url"
        if curl -fL -C - --connect-timeout 20 --retry 3 --retry-delay 3 \
                --progress-bar -o "$dest.part" "$url" &&
           tar -tzf "$dest.part" >/dev/null 2>&1; then
            mv "$dest.part" "$dest"
            return 0
        fi
        rm -f "$dest.part"
        log "下载或校验失败，尝试下一个源"
    done
    die "无法获取 $(basename "$dest")，可手动放入 $DL_DIR"
}

# 已有解压源码时完全不碰网络
prepare_source() {
    local archive="$1" dirname="$2" check_file="$3"
    shift 3
    local dir="$BUILD_DIR/$dirname"

    if [ -f "$dir/$check_file" ]; then
        log "使用本地源码: $dir"
        return
    fi

    fetch "$archive" "$@"
    rm -rf "$dir"
    log "解压 $(basename "$archive")"
    tar xzf "$archive" -C "$BUILD_DIR"
    [ -f "$dir/$check_file" ] || die "源码解压异常: $dir"
}

deps_match() {
    [ "$(cat "$OPENSSL_MARKER" 2>/dev/null)" = "$OPENSSL_VER" ] &&
    [ "$(cat "$LIBBNL_MARKER" 2>/dev/null)" = "$LIBBNL_VER" ]
}

openssl_ready() {
    [ "$(cat "$OPENSSL_MARKER" 2>/dev/null)" = "$OPENSSL_VER" ] &&
    [ -f "$PREFIX/lib/libssl.a" ] &&
    [ -f "$PREFIX/lib/libcrypto.a" ] &&
    [ -f "$PREFIX/include/openssl/ssl.h" ]
}

libnl_ready() {
    [ "$(cat "$LIBBNL_MARKER" 2>/dev/null)" = "$LIBBNL_VER" ] &&
    [ -f "$PREFIX/lib/libnl-3.a" ] &&
    [ -f "$PREFIX/lib/libnl-genl-3.a" ] &&
    [ -f "$PREFIX/lib/pkgconfig/libnl-3.0.pc" ]
}

# ---------------- 参数 ----------------
case "${1:-}" in
    --clean)
        log "清理 $BUILD_DIR 和 $OUT_DIR（保留 $DL_DIR）"
        rm -rf "$BUILD_DIR" "$OUT_DIR"
        ;;
    -h|--help)
        usage
        exit 0
        ;;
    "")
        ;;
    *)
        usage
        die "未知参数: $1"
        ;;
esac

# ---------------- 环境检查 ----------------
for t in curl tar make pkg-config; do
    need_cmd "$t"
done
[ -x "${CROSS_COMPILE}gcc" ] || die "交叉编译器不存在: ${CROSS_COMPILE}gcc"
[ -x "${CROSS_COMPILE}ar" ]  || die "交叉工具不存在: ${CROSS_COMPILE}ar"
[ -x "${CROSS_COMPILE}ranlib" ] || die "交叉工具不存在: ${CROSS_COMPILE}ranlib"
[ -x "${CROSS_COMPILE}strip" ] || die "交叉工具不存在: ${CROSS_COMPILE}strip"

mkdir -p "$DL_DIR" "$BUILD_DIR"

# 依赖目录里是旧版本时清空，避免错误复用 3.x 或其它版本库
if [ -d "$PREFIX" ] && [ -n "$(ls -A "$PREFIX" 2>/dev/null)" ] && ! deps_match; then
    log "依赖目录版本不匹配，清理重建: $PREFIX"
    rm -rf "$PREFIX"
fi
mkdir -p "$PREFIX" "$BIN_DIR"

log "交叉编译器: $(${CROSS_COMPILE}gcc -dumpmachine)"
log "目标: $(${CROSS_COMPILE}gcc --version | head -1)"

# ---------------- OpenSSL ----------------
build_openssl() {
    local src="$BUILD_DIR/openssl-$OPENSSL_VER"

    if openssl_ready; then
        log "检测到本地 OpenSSL 静态库，直接使用: $PREFIX/lib"
        return
    fi
    need_cmd perl

    prepare_source "$DL_DIR/openssl-$OPENSSL_VER.tar.gz" "openssl-$OPENSSL_VER" "Configure" \
        "https://www.openssl.org/source/openssl-$OPENSSL_VER.tar.gz" \
        "https://github.com/openssl/openssl/releases/download/OpenSSL_1_1_1w/openssl-$OPENSSL_VER.tar.gz"
    cd "$src"

    make clean >/dev/null 2>&1 || true
    log "配置 OpenSSL 1.1.1（静态、无 EC/引擎/测试）"
    ./Configure "$OPENSSL_TARGET" \
        --prefix="$PREFIX" \
        --openssldir=/etc/ssl \
        --cross-compile-prefix="$CROSS_COMPILE" \
        no-shared no-tests no-engine no-dso no-async no-threads \
        no-ec no-dsa no-idea no-mdc2 no-rc5 no-whirlpool no-seed no-camellia \
        no-aria no-bf no-cast no-chacha no-poly1305 no-blake2 no-scrypt no-siphash \
        no-rmd160 no-sm3 no-sm4 no-ocb no-cms no-ocsp no-ct no-ts no-srp no-srtp \
        no-psk no-comp no-ssl3 no-ssl3-method no-filenames no-pinshared \
        -Os -ffunction-sections -fdata-sections

    log "编译 OpenSSL"
    make -j"$JOBS"
    make install_sw
    echo "$OPENSSL_VER" > "$OPENSSL_MARKER"
}

# ---------------- libnl ----------------
build_libnl() {
    local src="$BUILD_DIR/libnl-$LIBBNL_VER"
    local tag="libnl${LIBBNL_VER//./_}"

    if libnl_ready; then
        log "检测到本地 libnl 静态库，直接使用: $PREFIX/lib"
        return
    fi
    need_cmd bison
    need_cmd flex

    prepare_source "$DL_DIR/libnl-$LIBBNL_VER.tar.gz" "libnl-$LIBBNL_VER" "configure" \
        "https://sources.buildroot.net/libnl/libnl-$LIBBNL_VER.tar.gz" \
        "https://github.com/thom311/libnl/releases/download/$tag/libnl-$LIBBNL_VER.tar.gz"
    cd "$src"

    make clean >/dev/null 2>&1 || true
    log "配置 libnl（静态、不编译命令行工具）"
    CC="${CROSS_COMPILE}gcc" \
    AR="${CROSS_COMPILE}ar" \
    RANLIB="${CROSS_COMPILE}ranlib" \
    STRIP="${CROSS_COMPILE}strip" \
    CFLAGS="-Os -ffunction-sections -fdata-sections" \
    ./configure \
        --host="$CONFIGURE_HOST" \
        --prefix="$PREFIX" \
        --disable-shared \
        --enable-static \
        --enable-cli=no \
        --disable-debug \
        --disable-dependency-tracking

    log "编译 libnl"
    make -j"$JOBS"
    make install
    echo "$LIBBNL_VER" > "$LIBBNL_MARKER"
}

# ---------------- wpa_supplicant ----------------
build_wpa_supplicant() {
    local src="$BUILD_DIR/wpa_supplicant-$WPA_VER"
    local dir="$src/wpa_supplicant"

    prepare_source "$DL_DIR/wpa_supplicant-$WPA_VER.tar.gz" "wpa_supplicant-$WPA_VER" "wpa_supplicant/Makefile" \
        "https://sources.buildroot.net/wpa_supplicant/wpa_supplicant-$WPA_VER.tar.gz" \
        "https://w1.fi/releases/wpa_supplicant-$WPA_VER.tar.gz"
    cd "$dir"

    log "生成精简 .config"
    cat > .config <<'EOF'
# 驱动：仅 nl80211 + libnl
CONFIG_DRIVER_NL80211=y
CONFIG_LIBNL32=y

# 加密后端
CONFIG_TLS=openssl

# 控制接口（供上层程序通过 wpa_ctrl 管理）
CONFIG_CTRL_IFACE=y

# 连接能力：WPA2-PSK + PMF + 11ac/11ax
CONFIG_IEEE80211W=y
CONFIG_IEEE80211AC=y
CONFIG_IEEE80211AX=y

# 基础运行配置
CONFIG_BACKEND=file
CONFIG_OS=unix
CONFIG_ELOOP=eloop

# 关闭调试输出以减小体积；排障时可注释掉
CONFIG_NO_STDOUT_DEBUG=y

# 未启用：WPA3-SAE、EAP/WPA-Enterprise、WPS、P2P、AP、Mesh、DBus
EOF

    export CC="${CROSS_COMPILE}gcc"
    export AR="${CROSS_COMPILE}ar"
    export RANLIB="${CROSS_COMPILE}ranlib"
    export STRIP="${CROSS_COMPILE}strip"
    export EXTRA_CFLAGS="-I$PREFIX/include -Oz -ffunction-sections -fdata-sections"
    export LDFLAGS="-L$PREFIX/lib -pthread -Wl,--gc-sections"
    if [ "$STATIC" = "1" ]; then
        export LDFLAGS="-static $LDFLAGS"
    fi

    export PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig"
    pkg-config --exists libnl-3.0 || die "pkg-config 找不到 libnl-3.0"
    pkg-config --exists libnl-genl-3.0 || die "pkg-config 找不到 libnl-genl-3.0"

    log "编译 wpa_supplicant / wpa_cli（$JOBS 线程）"
    make -j"$JOBS" wpa_supplicant wpa_cli

    [ -x wpa_supplicant ] || die "wpa_supplicant 编译失败"
    [ -x wpa_cli ] || die "wpa_cli 编译失败"
    install -m 0755 wpa_supplicant "$BIN_DIR/wpa_supplicant"
    install -m 0755 wpa_cli "$BIN_DIR/wpa_cli"
    "${CROSS_COMPILE}strip" -s "$BIN_DIR/wpa_supplicant" "$BIN_DIR/wpa_cli"
}

build_openssl
build_libnl
build_wpa_supplicant

# ---------------- 结果 ----------------
log "构建完成"
file "$BIN_DIR/wpa_supplicant" "$BIN_DIR/wpa_cli"
if "${CROSS_COMPILE}readelf" -d "$BIN_DIR/wpa_supplicant" | grep -q NEEDED; then
    echo "动态依赖:"
    "${CROSS_COMPILE}readelf" -d "$BIN_DIR/wpa_supplicant" | grep NEEDED
else
    echo "链接方式: 全静态（设备上无需额外库）"
fi
echo "功能: WPA2-PSK + PMF + 11ac/11ax, nl80211, 控制接口；无 WPA3/EAP/WPS/P2P/AP"
echo "wpa_supplicant: $BIN_DIR/wpa_supplicant ($(du -h "$BIN_DIR/wpa_supplicant" | cut -f1))"
echo "wpa_cli:        $BIN_DIR/wpa_cli ($(du -h "$BIN_DIR/wpa_cli" | cut -f1))"
echo "依赖头文件/库: $PREFIX"
