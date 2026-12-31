#!/bin/bash
# Run with the Harmattan GCC 14 cross toolchain and its relocated sysroot.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
: "${TOOLCHAIN:?}" "${SYSROOT:?}" "${WEBMEE:?set a dedicated build directory outside Quickddit}"
export JOBS=${JOBS:-4} PATH="$TOOLCHAIN/bin:$PATH"
revision=21522c3ec06aeb6a55f60bc89c54b540394c040c
if [[ ! -d $WEBMEE/.git ]]; then
    git clone https://github.com/zsavajji/webmee "$WEBMEE"
    git -C "$WEBMEE" checkout --detach "$revision"
fi
cd "$WEBMEE"
[[ $(git rev-parse HEAD) == "$revision" ]]
mkdir -p build/tarballs out/host/bin out/arm/{runtime,sysroot/{include/EGL,lib}}
while read -r hash file url; do
    [[ $url != */ ]] || url+=$file
    target=build/tarballs/$file
    if [[ ! -f $target ]]; then
        curl -fLSs --retry 3 "$url" -o "$target.part"
        mv "$target.part" "$target"
    fi
    echo "$hash  $target" | sha256sum -c -
done < <(paste deps/checksums.txt "$here/mirrors.txt")
sed -i 's|^DEVPREFIX=/opt/n9browser|DEVPREFIX=/opt/quickddit/login|' deps/toolchain.sh
printf '#!/bin/sh\nexec /usr/bin/pkg-config --static "$@"\n' > out/host/bin/pkg-config
chmod +x out/host/bin/pkg-config
for lib in libatomic.so.1 libstdc++.so.6; do
    cp -L "$(arm-none-linux-gnueabi-gcc -print-file-name="$lib")" out/arm/runtime/
done
sed -E 's/typedef int[[:space:]]+EGLNativeDisplayType;/typedef void *EGLNativeDisplayType;/' \
    "$SYSROOT/usr/include/EGL/eglplatform.h" > out/arm/sysroot/include/EGL/eglplatform.h
arm-none-linux-gnueabi-gcc -fPIC -O2 -c deps/compat/n9compat.c -o build/n9compat.o
arm-none-linux-gnueabi-ar rcs out/arm/sysroot/lib/libn9compat.a build/n9compat.o
for dep in icu glib graphics media net webkit-deps; do
    [[ ! -f build/.$dep-ok ]] || continue
    "deps/build-$dep.sh"
    touch "build/.$dep-ok"
done
deps/build-webkit.sh -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DCMAKE_C_FLAGS_RELEASE="-O1 -DNDEBUG"
ninja -C build-wpe -j"$JOBS"
DESTDIR="$PWD/out/arm/stage" ninja -C build-wpe install
backend/build-backend.sh
