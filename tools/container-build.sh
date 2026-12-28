#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Executes only in the existing SableOS-native SDK image, network disabled.
set -eu
umask 022
for item in /sysroot/usr/lib/pkgconfig/Qt6Core.pc /usr/lib/pkgconfig/Qt6Core.pc /usr/local/bin/cargo-aarch64; do
    test -f "$item" || { echo HOLD_SDK_LAYOUT >&2; exit 2; }
done
host_qt=$(sed -n 's/^Version: //p' /usr/lib/pkgconfig/Qt6Core.pc)
target_qt=$(sed -n 's/^Version: //p' /sysroot/usr/lib/pkgconfig/Qt6Core.pc)
test -n "$target_qt" && test "$host_qt" = "$target_qt" || {
    echo HOLD_HOST_TARGET_QT_MISMATCH >&2; exit 2;
}
rustc --version >/work/rustc-version.txt
cargo --version >/work/cargo-version.txt
printf '%s\n' "$target_qt" >/work/qt-version.txt
cmake -S /src -B /work/build -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE=/src/packaging/docker/alpine-aarch64.cmake \
    -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
    -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_INSTALL_LIBDIR=lib \
    -DCMAKE_SKIP_BUILD_RPATH=TRUE
cmake --build /work/build --parallel "${JOBS:-4}"
DESTDIR=/work/stage cmake --install /work/build
binary=/work/stage/usr/bin/sablehealth
test -x "$binary"
readelf -h "$binary" >/work/elf-header.txt
grep -Eq 'Machine:.*AArch64' /work/elf-header.txt || {
    echo HOLD_WRONG_BINARY_ARCHITECTURE >&2; exit 2;
}
readelf -l "$binary" >/work/elf-program-headers.txt
grep -q '/lib/ld-musl-aarch64.so.1' /work/elf-program-headers.txt || {
    echo HOLD_WRONG_BINARY_ABI >&2; exit 2;
}
readelf -d "$binary" >/work/elf-dependencies.txt
test -z "$(readelf -d "$binary" | grep -E '\((RPATH|RUNPATH)\)' || true)" || {
    echo HOLD_BUILD_RPATH >&2; exit 2;
}
cp /src/LICENSE /src/README.md /src/manifest.json /work/stage/
cp /work/source-commit /work/stage/SOURCE_COMMIT
cp /work/qt-version.txt /work/stage/QT_VERSION
tar -czf /work/sablehealth-aarch64-alpine-dev.tar.gz -C /work/stage .
(cd /work && sha256sum sablehealth-aarch64-alpine-dev.tar.gz >sablehealth-aarch64-alpine-dev.tar.gz.sha256)
echo PASS_DOCKER_ARM64_BUILD_NOT_DEVICE_ACCEPTANCE
