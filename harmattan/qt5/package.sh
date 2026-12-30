#!/usr/bin/env bash
set -euo pipefail
umask 022
: "${WORK:?Source the Qt 5 Harmattan SDK scripts/env.sh first}"
: "${N9_BUILD_DESIGN:?Set the path to the n9_build_design checkout}"
src=$(cd "$(dirname "$0")" && pwd)
out=$PWD
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
cd "$build"
"$WORK/host/bin/qmake" "$src/quickddit.pro"
make -j"${JOBS:-4}"
bash "$N9_BUILD_DESIGN/.opencode/skills/n9-build/scripts/package-deb.sh" \
    --app quickddit --version 2.0.0~alpha1 --binary "$build/quickddit" \
    --desktop "$src/quickddit.desktop" --icon "$src/../quickddit80.png" \
    --maintainer "Quickddit contributors <62014792+thisismartinn@users.noreply.github.com>" --description 'Quickddit anonymous Reddit reader for Harmattan' \
    --depends 'qt5-harmattan (>= 5.15.19-9), qt5-meego-components (>= 5.15.19-9), qt5-meego-inputcontext (>= 5.15.19-9)' \
    --extra-file "$src/../../LICENSE:/usr/share/doc/quickddit/copyright" --out "$out"
