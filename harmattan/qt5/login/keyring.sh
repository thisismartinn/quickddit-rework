#!/bin/bash
set -eu
cd "$(dirname "$0")"
b="${LOGIN_BUILD:-$WEBMEE/build-login}"
mkdir -p "$b"
qt="$SYSROOT/usr/include/qt4"
"$MOC47" keyring.cpp -o "$b/keyring.moc"
"$TOOLCHAIN/bin/arm-none-linux-gnueabi-g++" -std=gnu++11 -Os -fPIC -DQT_NO_DEBUG \
    -I"$b" -I"$qt" -I"$qt/QtCore" -I"$qt/QtDBus" -I"$SYSROOT/usr/include/signon-qt" \
    -I"$SYSROOT/usr/include/signon-qt/SignOn" keyring.cpp -static-libstdc++ -static-libgcc \
    -Wl,--dynamic-linker,/lib/ld-linux.so.3 -lsignon-qt -lQtCore -lQtDBus -o "$b/quickddit-keyring"
"$TOOLCHAIN/bin/arm-none-linux-gnueabi-g++" -std=gnu++11 -Os -fPIC -DQT_NO_DEBUG \
    -I"$qt" -I"$qt/QtCore" -I"$qt/QtDBus" -I"$qt/QtGui" -I"$SYSROOT/usr/include/MDataUri" -I"$SYSROOT/usr/include/meegotouch" \
    share.cpp -static-libstdc++ -static-libgcc -Wl,--dynamic-linker,/lib/ld-linux.so.3 \
    -lmaemomeegotouchshareuiinterface -lmeegotouchcore -lmdatauri -lQtCore -lQtDBus -o "$b/quickddit-share"
