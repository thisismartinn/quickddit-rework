#!/usr/bin/env bash
set -euo pipefail
umask 022
: "${WORK:?Source the Qt 5 Harmattan SDK scripts/env.sh first}"
: "${N9_BUILD_DESIGN:?Set the path to the n9_build_design checkout}"
src=$(cd "$(dirname "$0")" && pwd)
: "${WEBMEE:?Build the private WebMee payload with login/engine.sh and login/stage.sh}"
payload="$WEBMEE/out/arm/quickddit"
for exe in bin/{quickddit-login,quickddit-keyring,webmee-engine} libexec/wpe-webkit-2.0/{WPEWebProcess,WPENetworkProcess}; do
    test -x "$payload/$exe" || { echo "Missing $exe in login payload" >&2; exit 1; }
done
out=$PWD
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
cd "$build"
"$WORK/host/bin/qmake" "$src/quickddit.pro"
make -j"${JOBS:-4}"
bash "$N9_BUILD_DESIGN/.opencode/skills/n9-build/scripts/package-deb.sh" \
    --app quickddit --version 2.0.0~alpha6 --binary "$build/quickddit" \
    --desktop "$src/quickddit.desktop" --icon "$src/../quickddit80.png" \
    --maintainer "Quickddit contributors <62014792+thisismartinn@users.noreply.github.com>" --description 'Quickddit Reddit reader for Harmattan' \
    --depends 'libqt4-declarative, libqt4-opengl, libxcomposite1, libsignon-qt0, qt5-harmattan (>= 5.15.19-9), qt5-meego-components (>= 5.15.19-9), qt5-meego-inputcontext (>= 5.15.19-9)' \
    --extra-file "$payload:/opt/quickddit/login" \
    --extra-file "$src/../../LICENSE:/usr/share/doc/quickddit/copyright" --out "$out"
