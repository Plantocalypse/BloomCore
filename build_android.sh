#!/usr/bin/env sh
# Usage: ANDROID_NDK_HOME=/path/to/ndk ./build_android.sh
set -eu
: "${ANDROID_NDK_HOME:?set ANDROID_NDK_HOME to your NDK folder}"
for abi in arm64-v8a armeabi-v7a; do
  cmake -S . -B "build/$abi" \
    -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI="$abi" -DANDROID_PLATFORM=android-21 -DANDROID_STL=c++_static \
    -DBLOOMCORE_TESTS=OFF -DCMAKE_BUILD_TYPE=Release
  cmake --build "build/$abi"
done
