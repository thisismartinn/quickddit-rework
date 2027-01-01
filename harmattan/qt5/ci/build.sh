#!/usr/bin/env bash
# Run in a fresh x86-64 Ubuntu container with the source mounted at /project.
set -euo pipefail
[[ ${ACCEPT_NOKIA_LICENSE:-} == yes ]] || { echo 'Nokia Qt SDK license acceptance required'; exit 1; }
export DEBIAN_FRONTEND=noninteractive QT_SDK_PATH=/opt/QtSDK
export WORK=/sdk/qt5-harmattan HARMATTAN_TOOLCHAIN=/sdk/harmattan-toolchain N9_BUILD_DESIGN=/sdk/n9_build_design
apt-get update
apt-get install -y --no-install-recommends build-essential git perl python3 pkg-config flex bison gperf \
    meson ninja-build cmake rsync curl ca-certificates xz-utils dpkg-dev unzip xvfb xauth libglib2.0-0t64 \
    libgl1 libfontconfig1 libxrender1 libxext6 libx11-6 libsm6 file wget texinfo libgmp-dev libmpfr-dev \
    libmpc-dev zlib1g-dev cpio qttools5-dev-tools
download() {
    curl --retry 4 --fail --location --silent --show-error "$1" -o "$2"
    printf '%s  %s\n' "$3" "$2" | sha256sum --check
}
checkout() {
    git init -q "/sdk/${1##*/}"
    git -C "/sdk/${1##*/}" fetch -q --depth 1 "https://github.com/$1.git" "$2"
    git -C "/sdk/${1##*/}" checkout -q --detach "$2"
}
mkdir /sdk
cd /sdk
checkout zsavajji/qt5-harmattan cbeeec95e36c8c156abdd002db2fc09df2e63cf0
checkout zsavajji/harmattan-toolchain f6170ef561ac41eefabbd498acfc2695029b6fd5
checkout thisismartinn/n9_build_design b66deff74786562b4d520f299f51e240439ace2f
installer=QtSdk-offline-linux-x86_64-v1.2.1
download "https://github.com/mpwsh/n9-build/releases/download/sdk-assets/$installer.zip" sdk.zip 7025d1d6e7d83b5ded610290519b0fae2fc825dcb1fb86790266bd4a2313a99b
download https://raw.githubusercontent.com/mpwsh/n9-build/dbca09dc747f3c5683448fe2c0a274d8f55113f0/install.qs install.qs 1d258122474931b30e0c319444ab006a72dd0a2628c6740f82da877e7dd1c62e
unzip -q sdk.zip "$installer.run"
mkdir -p /sdk/home/.local/share/applications
HOME=/sdk/home timeout 15m xvfb-run -a "./$installer.run" --script install.qs
rm sdk.zip "$installer.run"
cd "$WORK"
source scripts/env.sh
if [[ ! -f $MADDE_SYSROOT/usr/include/features.h ]]; then
    "$QT_SDK_PATH/Madde/bin/mad-admin" create harmattan_10.2011.34-1_rt1.2
fi
test -f "$MADDE_SYSROOT/usr/include/features.h"
mkdir -p build/toolchain build/deps/dl
download https://ftp.gnu.org/gnu/binutils/binutils-2.42.tar.xz build/toolchain/binutils-2.42.tar.xz f6e4d41fd5fc778b06b7891457b3620da5ecea1006c6a4a41ae998109f85a800
download https://ftp.gnu.org/gnu/gcc/gcc-14.2.0/gcc-14.2.0.tar.xz build/toolchain/gcc-14.2.0.tar.xz a7b39bc69cbf9e25826c5a60ab26477001f7c08d85cec04bc0e29cabed6f3cc9
download https://download-mirror.savannah.gnu.org/releases/freetype/freetype-old/freetype-2.4.3.tar.bz2 build/deps/dl/freetype-2.4.3.tar.bz2 b4e626db62fd1b4549ff5d57f5eca3a41631fd6066adf8a31c11879b51249afc
download https://xorg.freedesktop.org/releases/individual/lib/libX11-1.4.3.tar.bz2 build/deps/dl/libX11-1.4.3.tar.bz2 38b5ddd93291714a46a02cb8a5dd94b995a04ed76a608551c44d1598e113635a
download https://www.freedesktop.org/software/fontconfig/release/fontconfig-2.8.0.tar.gz build/deps/dl/fontconfig-2.8.0.tar.gz fa2a1c6eea654d9fce7a4b1220f10c99cdec848dccaf1625c01f076b31382335
step() {
    echo "Starting $*"
    if ! "$@" >/sdk/step.log 2>&1; then
        tail -120 /sdk/step.log
        exit 1
    fi
    tail -3 /sdk/step.log
    df -h /sdk
}
step scripts/fetch-sources.sh
step scripts/build-toolchain.sh
test -x cross/bin/arm-none-linux-gnueabi-g++
rm -rf /sdk/qt5-harmattan/build/toolchain
step scripts/build-deps.sh
step scripts/build-qt.sh configure qtbase qtdeclarative
cd /output
/project/harmattan/qt5/package.sh
test "$(dpkg-deb -f quickddit_*_armel.deb Architecture)" = armel
dpkg-deb -I quickddit_*_armel.deb | grep digsigsums
sha256sum quickddit_*_armel.deb > SHA256SUMS
