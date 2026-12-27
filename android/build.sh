#!/usr/bin/env bash
# SPDX-License-Identifier: MPL-2.0
# Builds the Android APK. Needs ANDROID_HOME, ANDROID_NDK_HOME, a JDK, cmake, and SDL3's sources in $1.
# Usage: android/build.sh <SDL dir> <out dir> [keystore]
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
sdl="$(cd "$1" && pwd)"
mkdir -p "$2"
out="$(cd "$2" && pwd)"
ks="${3:-$out/debug.keystore}"
bt="$(ls -d "$ANDROID_HOME"/build-tools/* | sort -V | tail -1)"
jar="$(ls -d "$ANDROID_HOME"/platforms/android-*/android.jar | sort -V | tail -1)"

cmake -S "$here" -B "$out/native" -DSDL_DIR="$sdl" -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 -DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON
cmake --build "$out/native" --parallel

mkdir -p "$out/classes" "$out/apk/lib/arm64-v8a"
javac -nowarn -source 8 -target 8 -classpath "$jar" -d "$out/classes" "$sdl"/android-project/app/src/main/java/org/libsdl/app/*.java "$here"/java/br/opengtr2/*.java
"$bt/d8" --min-api 24 --lib "$jar" --output "$out/apk" $(find "$out/classes" -name '*.class')
cp "$(find "$out/native" -name libSDL3.so | head -1)" "$(find "$out/native" -name libmain.so | head -1)" "$out/apk/lib/arm64-v8a/"
"$ANDROID_NDK_HOME"/toolchains/llvm/prebuilt/*/bin/llvm-strip "$out"/apk/lib/arm64-v8a/*.so
"$bt/aapt2" link -I "$jar" --manifest "$here/AndroidManifest.xml" -o "$out/unaligned.apk"
(cd "$out/apk" && zip -qr ../unaligned.apk classes.dex lib)
"$bt/zipalign" -f 4 "$out/unaligned.apk" "$out/aligned.apk"
[ -f "$ks" ] || keytool -genkeypair -keystore "$ks" -storepass android -keypass android -alias debug -keyalg RSA \
  -keysize 2048 -validity 10000 -dname CN=OpenGTR2-debug
"$bt/apksigner" sign --ks "$ks" --ks-pass pass:android --out "$out/Open-GTR2.apk" "$out/aligned.apk"
"$bt/apksigner" verify "$out/Open-GTR2.apk"
