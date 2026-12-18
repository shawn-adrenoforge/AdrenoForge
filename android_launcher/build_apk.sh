#!/usr/bin/env bash
set -euo pipefail

SDK=/opt/android-sdk
NDK="$SDK/ndk/27.2.12479018"
BT="$SDK/build-tools/34.0.0"
PLATFORM="$SDK/platforms/android-34/android.jar"
GLSLC="$NDK/shader-tools/linux-x86_64/glslc"

DIR="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$DIR/.." && pwd)"
OUT="$DIR/build"
NDK_BUILD="$REPO/build-android-arm64"

rm -rf "$OUT"
mkdir -p "$OUT/classes" "$OUT/dex" "$OUT/assets/shaders" "$OUT/assets/cartridges" "$OUT/lib/arm64-v8a"

echo "=== 1. COMPILING SPIR-V SHADERS WITH NDK GLSLC (SPIR-V 1.5 / Vulkan 1.2) ==="
for s in "$REPO"/runtime/shaders/*.vert "$REPO"/runtime/shaders/*.frag "$REPO"/runtime/shaders/*.comp; do
  base="$(basename "$s")"
  "$GLSLC" --target-env=vulkan1.2 -O "$s" -o "$OUT/assets/shaders/${base}.spv"
done

echo "=== 2. CROSS-COMPILING arm64-v8a libadrenoforge_jni.so (VULKAN 1.3 + OFFICIAL LUAU ARM64-JIT) ==="
cmake -S "$REPO" -B "$NDK_BUILD" \
  -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-33 \
  -DANDROID_STL=c++_static \
  -DCMAKE_BUILD_TYPE=Release \
  -DADRENOFORGE_ENABLE_VULKAN=ON \
  -DADRENOFORGE_ENABLE_LUAU=ON \
  -DADRENOFORGE_ANDROID_TARGET=ON
cmake --build "$NDK_BUILD" --target adrenoforge_jni -j4

cp "$NDK_BUILD/libadrenoforge_jni.so" "$OUT/lib/arm64-v8a/libadrenoforge_jni.so"
"$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip" --strip-unneeded "$OUT/lib/arm64-v8a/libadrenoforge_jni.so"
cp "$REPO"/dist/*.agpak "$OUT/assets/cartridges/"
mkdir -p "$OUT/assets/ui" "$OUT/assets/models" "$OUT/assets/textures"
cp "$DIR"/assets/ui/*.png "$OUT/assets/ui/"
cp "$DIR"/assets/models/*.glb "$OUT/assets/models/"
cp "$DIR"/assets/textures/*.astc "$OUT/assets/textures/"

echo "=== 3. COMPILING JAVA + DEX + PACKAGING ZERO-COPY APK ==="
javac -source 8 -target 8 -bootclasspath "$PLATFORM" -cp "$PLATFORM" -d "$OUT/classes" \
  "$DIR/src/com/adrenoforge/launcher/HudOverlayView.java" \
  "$DIR/src/com/adrenoforge/launcher/MainActivity.java"

"$BT/d8" --min-api 28 --lib "$PLATFORM" --output "$OUT/dex" "$OUT/classes/com/adrenoforge/launcher/"*.class

"$BT/aapt2" link -I "$PLATFORM" --manifest "$DIR/AndroidManifest.xml" \
  -A "$OUT/assets" -o "$OUT/unsigned.apk"

(cd "$OUT/dex" && zip -q "$OUT/unsigned.apk" classes.dex)
(cd "$OUT" && zip -q -0 "$OUT/unsigned.apk" lib/arm64-v8a/libadrenoforge_jni.so)

"$BT/zipalign" -f -p 4 "$OUT/unsigned.apk" "$OUT/aligned.apk"

KS="$DIR/debug.keystore"
if [ ! -f "$KS" ]; then
  keytool -genkeypair -v -keystore "$KS" -storepass android -alias androiddebugkey \
    -keypass android -keyalg RSA -keysize 2048 -validity 10000 \
    -dname "CN=AdrenoForge,O=AdrenoForge,C=US" >/dev/null 2>&1
fi

"$BT/apksigner" sign --ks "$KS" --ks-pass pass:android --key-pass pass:android \
  --out "$OUT/AdrenoForgeLauncher.apk" "$OUT/aligned.apk"

ls -lh "$OUT/AdrenoForgeLauncher.apk" "$OUT/lib/arm64-v8a/libadrenoforge_jni.so"
