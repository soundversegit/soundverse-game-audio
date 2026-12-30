#!/bin/bash
# Builds soundverse.h for every platform this machine can build for.   native/build.sh <out folder> [mac windows linux wasm android ios]
# mac: Apple's clang. windows, linux, wasm: Zig (ZIG=/path/to/zig). android: the NDK (NDK=/path/to/ndk). ios: a Mac with Xcode.
# What has no tools here is left out and said so; it never counts as built.
cd "$(dirname "$0")/.." || exit 1
OUT=$1; shift; [ -n "$OUT" ] || { echo "where to?"; exit 2; }
mkdir -p "$OUT"; WHAT=${*:-mac windows linux wasm android ios}
FLAGS=(-std=c++20 -O3 -DNDEBUG -fvisibility=hidden -fvisibility-inlines-hidden -Wall -Wextra -ISource/SoundverseAudio/Public -Inative)
one() { # name, then the command; its words go to a log
	local N=$1; shift
	if "$@" > "$OUT/$N.log" 2>&1; then echo "built $N ($(grep -c 'warning:' "$OUT/$N.log") warnings)"; else echo "FAILED $N"; grep -m5 -E 'error|undefined' "$OUT/$N.log"; fi
}
for T in $WHAT; do case $T in
mac) mkdir -p "$OUT/mac"; one mac clang++ "${FLAGS[@]}" -mmacosx-version-min=12.0 -arch arm64 -arch x86_64 -dynamiclib -install_name @rpath/libsoundverse.dylib native/soundverse.cpp -o "$OUT/mac/libsoundverse.dylib" ;;
windows|linux|wasm) [ -x "$ZIG" ] || { echo "no Zig here: $T not built"; continue; }
	case $T in
	windows) for A in x86_64 aarch64; do mkdir -p "$OUT/windows-$A"; one windows-$A "$ZIG" c++ -target $A-windows-gnu "${FLAGS[@]}" -shared -s native/soundverse.cpp -o "$OUT/windows-$A/soundverse.dll"; done ;;
	linux) for A in x86_64 aarch64; do mkdir -p "$OUT/linux-$A"; one linux-$A "$ZIG" c++ -target $A-linux-gnu.2.28 "${FLAGS[@]}" -fPIC -shared -Wl,-soname,libsoundverse.so -s native/soundverse.cpp -o "$OUT/linux-$A/libsoundverse.so"; done ;;
	wasm) mkdir -p "$OUT/wasm"; E=(); for N in $(grep -oE '\bsv_[a-z_]+\(' native/soundverse.h | tr -d '(' | sort -u); do E+=("-Wl,--export=$N"); done
		one wasm "$ZIG" c++ -target wasm32-wasi -mexec-model=reactor "${FLAGS[@]}" -DSV_STATIC -msimd128 -fno-exceptions -fno-rtti -s -Wl,-z,stack-size=1048576 "${E[@]}" native/soundverse.cpp -o "$OUT/wasm/soundverse.wasm" ;;
	esac ;;
android) [ -d "$NDK" ] || { echo "no Android NDK here: android not built"; continue; }
	B=$(ls -d "$NDK"/toolchains/llvm/prebuilt/*/bin | head -1)
	for A in arm64-v8a:aarch64-linux-android26 x86_64:x86_64-linux-android26; do mkdir -p "$OUT/android/${A%%:*}"; X=(); [ -f android/jni.cpp ] && X=(android/jni.cpp -laaudio -llog)
		one android-${A%%:*} "$B/clang++" --target=${A#*:} "${FLAGS[@]}" -fPIC -shared -static-libstdc++ -Wl,-soname,libsoundverse.so -Wl,-z,max-page-size=16384 -s native/soundverse.cpp "${X[@]}" -o "$OUT/android/${A%%:*}/libsoundverse.so"; done ;;
ios) xcrun --sdk iphoneos --show-sdk-path > /dev/null 2>&1 || { echo "no Xcode here: ios not built"; continue; }
	for K in iphoneos:arm64-apple-ios15.0 iphonesimulator:arm64-apple-ios15.0-simulator; do mkdir -p "$OUT/ios/${K%%:*}"
		one ios-${K%%:*} bash -c 'S=$(xcrun --sdk "$0" --show-sdk-path) && xcrun clang++ -target "$1" -isysroot "$S" "${@:3}" -DSV_STATIC -c native/soundverse.cpp -o "$2/soundverse.o" && xcrun libtool -static "$2/soundverse.o" -o "$2/libsoundverse.a"' ${K%%:*} ${K#*:} "$OUT/ios/${K%%:*}" "${FLAGS[@]}"; done ;;
esac; done
