#!/bin/bash
set -eu
cd "$(dirname "$0")"
src="$WEBMEE/shell"
b="$WEBMEE/build-login"
mkdir -p "$b"
: "${MOC47:?Set MOC47 to the Nokia SDK moc}"
qt="$SYSROOT/usr/include/qt4"
for name in browserengine webviewitem; do
    "$MOC47" "$src/$name.h" -o "$b/moc_$name.cpp"
done
"$(dirname "$MOC47")/rcc" login.qrc -o "$b/resource.cpp"
# Do not read WebMee preferences or open its log. There is no Share UI here.
sed -e 's|/opt/n9browser|/opt/quickddit/login|g' \
    -e '/^#include <MDataUri>/d' -e '/^#include .*shareuiinterface/d' \
    -e '/^void BrowserEngine::shareLink/,/^}/cvoid BrowserEngine::shareLink(const QString \&) {}' \
    -e '/^    QDir().mkpath(settingsDir());/,/^}/c    m_javascript = true;\n}' \
    -e '/^    m_log.setFileName/,/m_log.write/d' \
    "$src/browserengine.cpp" > "$b/browser.cpp"
"$TOOLCHAIN/bin/arm-none-linux-gnueabi-g++" -std=gnu++11 -Os -fPIC -fpermissive -DQT_NO_DEBUG \
    -I"$src" -I"$qt" -I"$qt/QtCore" -I"$qt/QtGui" -I"$qt/QtDeclarative" -I"$qt/QtOpenGL" -I"$qt/QtNetwork" \
    login.cpp "$b"/{browser,moc_browserengine,moc_webviewitem,resource}.cpp "$src/webviewitem.cpp" \
    -static-libstdc++ -static-libgcc -Wl,--dynamic-linker,/lib/ld-linux.so.3 \
    -lQtDeclarative -lQtOpenGL -lQtGui -lQtCore -lXcomposite -lX11 -lEGL -lGLESv2 \
    -o "$b/quickddit-login"
