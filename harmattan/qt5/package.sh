#!/usr/bin/env bash
set -euo pipefail
umask 022
: "${WORK:?Source the Qt 5 Harmattan SDK scripts/env.sh first}"
: "${N9_BUILD_DESIGN:?Set the path to the n9_build_design checkout}"
src=$(cd "$(dirname "$0")" && pwd)
out=$PWD
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
extra=""
if [[ ${WITH_WEBMEE:-0} == 1 ]]; then
    payload="${WEBMEE:?Run login/engine.sh and login/stage.sh first}/out/arm/quickddit"
    extra="libqt4-declarative, libqt4-opengl, libxcomposite1, "
    for exe in bin/{quickddit-login,webmee-engine} libexec/wpe-webkit-2.0/{WPEWebProcess,WPENetworkProcess}; do
        test -x "$payload/$exe" || { echo "Missing $exe in login payload" >&2; exit 1; }
    done
else
    payload="$build/login"
    export TOOLCHAIN="$WORK/cross" SYSROOT="$WORK/sysroot"
    export MOC47=${MOC47:-$(echo "$QT_SDK_PATH"/Madde/tools/qt-tools*/bin/moc)}
    LOGIN_BUILD="$build/helper" "$src/login/keyring.sh"
    install -Dm755 "$build/helper/quickddit-keyring" "$payload/bin/quickddit-keyring"
    install -Dm755 "$build/helper/quickddit-share" "$payload/bin/quickddit-share"
    "$TOOLCHAIN/bin/arm-none-linux-gnueabi-strip" --strip-unneeded "$payload"/bin/quickddit-*
fi
cd "$build"
"$WORK/host/bin/qmake" "$src/quickddit.pro"
make -j"${JOBS:-4}"
bash "$N9_BUILD_DESIGN/.opencode/skills/n9-build/scripts/package-deb.sh" \
    --app quickddit --version 2.0.0~alpha14 --binary "$build/quickddit" \
    --desktop "$src/quickddit.desktop" --icon "$src/../quickddit80.png" \
    --maintainer "Quickddit contributors <62014792+thisismartinn@users.noreply.github.com>" --description 'Quickddit Reddit reader for Harmattan' \
    --depends "${extra}maemo-meegotouch-interfaces, libmdatauri0, libsignon-qt0, qt5-harmattan (>= 5.15.19-9), qt5-meego-components (>= 5.15.19-9), qt5-meego-inputcontext (>= 5.15.19-9)" \
    --extra-file "$src/qr/qrcodegen.txt:/usr/share/doc/quickddit/qrcodegen.txt" \
    --extra-file "$payload:/opt/quickddit/login" \
    --extra-file "$src/../../LICENSE:/usr/share/doc/quickddit/copyright" --out "$out"
