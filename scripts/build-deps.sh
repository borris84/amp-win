#!/bin/bash
# Builds the libraries amp-win links statically (curl, Opus, libgsm) from pinned,
# checksummed source releases, and installs them into a prefix.
#
#   scripts/build-deps.sh <prefix> [<cmake toolchain file>]
#
# Natively (MSYS2 CLANG64 or CLANGARM64 shell) leave out the toolchain file. To
# cross-compile from Linux give one (see cmake/mingw-cross.cmake) and set CC and AR.
#
# curl uses Schannel (Windows' own TLS and certificate store), so there is no
# OpenSSL to build or ship.
set -euo pipefail

PREFIX=$(realpath -m "$1")
TOOLCHAIN=${2:+$(realpath "$2")}
JOBS=${JOBS:-$(nproc 2>/dev/null || echo 4)}
CC=${CC:-cc}
AR=${AR:-ar}
WORK=${WORK:-$PREFIX/.work}

CURL_VER=8.24.0
CURL_SHA=879678355aba249bff88332d297dae28c606dbd435720faa52d166c2abf15ef4
OPUS_VER=1.6.1
OPUS_SHA=6ffcb593207be92584df15b32466ed64bbec99109f007c82205f0194572411a1
GSM_VER=1.0.24
GSM_SHA=a3c40c6471928383f4abfcb2e8f24012a1f562be2f17b8d672145d5986681a92

STAMP="$PREFIX/.deps-curl$CURL_VER-opus$OPUS_VER-gsm$GSM_VER"
if [ -f "$STAMP" ]; then
    echo "Libraries already built in $PREFIX"
    exit 0
fi

mkdir -p "$WORK" "$PREFIX/include" "$PREFIX/lib"
cd "$WORK"

fetch() { # url sha256
    local f=${1##*/}
    [ -f "$f" ] || curl -fsSL -o "$f" "$1"
    echo "$2  $f" | sha256sum -c - >/dev/null || { echo "Checksum mismatch: $f" >&2; exit 1; }
    tar xzf "$f"
}

CMAKE_ARGS=(-G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PREFIX"
    -DBUILD_SHARED_LIBS=OFF -DCMAKE_POLICY_VERSION_MINIMUM=3.5)
[ -n "$TOOLCHAIN" ] && CMAKE_ARGS+=(-DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN")

# ----- curl -----------------------------------------------------------------
fetch https://curl.se/download/curl-$CURL_VER.tar.gz $CURL_SHA
cmake -S curl-$CURL_VER -B build-curl "${CMAKE_ARGS[@]}" \
    -DCURL_USE_SCHANNEL=ON -DCURL_USE_OPENSSL=OFF -DCURL_USE_LIBPSL=OFF -DUSE_LIBIDN2=OFF \
    -DCURL_ZLIB=OFF -DCURL_BROTLI=OFF -DCURL_ZSTD=OFF -DUSE_NGHTTP2=OFF -DCURL_USE_LIBSSH2=OFF \
    -DCURL_USE_LIBSSH=OFF -DCURL_USE_GSSAPI=OFF -DUSE_WIN32_IDN=ON -DENABLE_UNICODE=OFF \
    -DHTTP_ONLY=ON -DBUILD_CURL_EXE=OFF -DBUILD_TESTING=OFF -DBUILD_EXAMPLES=OFF \
    -DBUILD_LIBCURL_DOCS=OFF -DBUILD_MISC_DOCS=OFF -DENABLE_CURL_MANUAL=OFF -DCURL_DISABLE_INSTALL=OFF \
    -DCURL_STATIC_CRT=OFF > build-curl.log
cmake --build build-curl -j"$JOBS" > /dev/null
cmake --install build-curl > /dev/null

# ----- Opus -----------------------------------------------------------------
# On ARM64 Windows, Opus can't detect the CPU's features at run time, and every
# Windows on ARM CPU has NEON: so it is assumed.
OPUS_ARGS=()
case "$($CC -dumpmachine 2>/dev/null)" in
    # (Opus's headers declare the NEON functions only with OPUS_ARM_MAY_HAVE_NEON_INTR,
    # which its CMake build sets only with run-time detection)
    aarch64*|arm64*) OPUS_ARGS=(-DOPUS_MAY_HAVE_NEON=OFF -DOPUS_PRESUME_NEON=ON
        "-DCMAKE_C_FLAGS=-DOPUS_ARM_MAY_HAVE_NEON -DOPUS_ARM_MAY_HAVE_NEON_INTR") ;;
esac
fetch https://downloads.xiph.org/releases/opus/opus-$OPUS_VER.tar.gz $OPUS_SHA
cmake -S opus-$OPUS_VER -B build-opus "${CMAKE_ARGS[@]}" "${OPUS_ARGS[@]}" \
    -DOPUS_BUILD_TESTING=OFF -DOPUS_BUILD_PROGRAMS=OFF -DOPUS_INSTALL_PKG_CONFIG_MODULE=OFF \
    -DOPUS_INSTALL_CMAKE_CONFIG_MODULE=OFF -DOPUS_STACK_PROTECTOR=OFF -DOPUS_FORTIFY_SOURCE=OFF > build-opus.log
cmake --build build-opus -j"$JOBS" > /dev/null
cmake --install build-opus > /dev/null

# ----- libgsm (a plain Makefile: just compile the library's sources) ---------
fetch https://www.quut.com/gsm/gsm-$GSM_VER.tar.gz $GSM_SHA
GSM_DIR=$(ls -d gsm-1.0*/ | head -1)
rm -rf build-gsm && mkdir build-gsm
for s in add code debug decode long_term lpc preprocess rpe gsm_destroy gsm_decode gsm_encode \
         gsm_explode gsm_implode gsm_create gsm_print gsm_option short_term table; do
    $CC -c -O2 -DNeedFunctionPrototypes=1 -DSASR -DWAV49 -w -I"$GSM_DIR/inc" \
        "$GSM_DIR/src/$s.c" -o build-gsm/$s.o
done
rm -f "$PREFIX/lib/libgsm.a"
$AR rcs "$PREFIX/lib/libgsm.a" build-gsm/*.o
cp "$GSM_DIR/inc/gsm.h" "$PREFIX/include/"

touch "$STAMP"
echo "Libraries built in $PREFIX"
