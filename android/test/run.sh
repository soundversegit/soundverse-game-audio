#!/bin/bash
# The scene through Soundverse.java on a running phone or emulator.   android/test/run.sh <build folder> <reference.f32>
# Wants JAVA_HOME and ANDROID_HOME, and native/build.sh <build folder> android before it.
cd "$(dirname "$0")/../.." || exit 1; OUT=$1; REF=$2; A=$ANDROID_HOME/platform-tools/adb; T=$(ls -d "$ANDROID_HOME"/build-tools/* | tail -1); L=$(ls -d "$ANDROID_HOME"/platforms/* | tail -1)/android.jar; D=/data/local/tmp/soundverse
rm -rf "$OUT/java"; mkdir -p "$OUT/java/c" "$OUT/java/t"
"$JAVA_HOME/bin/javac" -Xlint:all -Werror --release 11 -d "$OUT/java/c" android/src/main/java/ai/soundverse/gameaudio/Soundverse.java && "$JAVA_HOME/bin/javac" --release 11 -cp "$OUT/java/c" -d "$OUT/java/t" android/test/Scene.java || exit 1
"$JAVA_HOME/bin/java" -cp "$T/lib/d8.jar" com.android.tools.r8.D8 --min-api 26 --lib "$L" --output "$OUT/java" $(find "$OUT/java/c" "$OUT/java/t" -name '*.class') || exit 1
ABI=$("$A" shell getprop ro.product.cpu.abi | tr -d '\r'); "$A" shell mkdir -p $D
"$A" push "$OUT/java/classes.dex" "$OUT/android/$ABI/libsoundverse.so" tests/platform/scene.txt $D/ > /dev/null || exit 1
"$A" shell "cd $D && rm -f out.f32 && CLASSPATH=classes.dex app_process -Dsoundverse.library=$D/libsoundverse.so / Scene scene.txt out.f32"; X=$?
"$A" pull $D/out.f32 "$OUT/java.f32" > /dev/null && /usr/bin/python3 -I tests/platform/compare.py "$REF" "$OUT/java.f32" || X=1
exit $X
