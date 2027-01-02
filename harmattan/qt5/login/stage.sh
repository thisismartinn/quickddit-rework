#!/bin/bash
# Assemble only the private Quickddit login payload. Never invoke device deployment.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
cd "$WEBMEE"
[[ $(git rev-parse HEAD) == 21522c3ec06aeb6a55f60bc89c54b540394c040c ]]
python3 "$here/adapt.py" "$WEBMEE"
sed 's|app/n9engine.c|build/login-engine.c|' app/build-app.sh >build/compile-login.sh
sh build/compile-login.sh
"$here/shell.sh"
"$here/keyring.sh"

# Use WebMee's staging recipe with the same private path baked into WebKit.
sed -e 's#^ROOT=.*#ROOT=$WEBMEE#' -e 's|/opt/n9browser|/opt/quickddit/login|g' -e 's|$HOME/cross/arm-harmattan|$TOOLCHAIN|g' \
    -e '/^# STAGE_ONLY/,$d' deploy.sh >build/stage-login.sh
pkg="$WEBMEE/out/arm/quickddit"
PKG="$pkg" STAGE_ONLY=1 sh build/stage-login.sh
install -m755 build-login/quickddit-{login,keyring,share} "$pkg/bin/"
"$TOOLCHAIN/bin/arm-none-linux-gnueabi-strip" --strip-unneeded "$pkg"/bin/quickddit-*
# Never ship local trust overrides from the build machine.
cat /usr/share/ca-certificates/mozilla/*.crt > "$pkg/etc/ssl/ca-certificates.crt"
test -s "$pkg/etc/ssl/ca-certificates.crt"
find "$pkg" -type d -exec chmod 755 {} +
find "$pkg" -type f -exec chmod a+r {} +
chmod 755 "$pkg"/bin/* "$pkg"/libexec/wpe-webkit-2.0/*
