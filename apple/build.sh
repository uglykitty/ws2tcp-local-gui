#!/bin/bash
# Build only. Never install, activate, launch or sign either bundle.
set -euo pipefail
cd "$(dirname "$0")"
export PATH="$HOME/.cargo/bin:/opt/homebrew/bin:$PATH"
export MACOSX_DEPLOYMENT_TARGET=13.0 IPHONEOS_DEPLOYMENT_TARGET=16.0
export CARGO_TARGET_DIR="$PWD/Bridge/target"
bundle=net.wangguofang.ws2tcp.vpn
case ${1:-all} in
    all) ./build.sh macos; ./build.sh ios; exit ;;
    macos|ios) platform=$1 ;;
    *) echo "usage: $0 [macos|ios|all]" >&2; exit 2 ;;
esac
out="$PWD/build/$platform"
app="$out/ws2tcp.app"
sources=(Tunnel/PacketTunnelProvider.swift)
flags=(-application-extension)
if [[ $platform == macos ]]; then
    sdk=macosx; rust=aarch64-apple-darwin; target=arm64-apple-macos13.0
    host="$app/Contents/MacOS"
    ext="$app/Contents/Library/SystemExtensions/$bundle.tunnel.systemextension/Contents/MacOS"
    sources+=(Tunnel/main.swift)
else
    sdk=iphoneos; rust=aarch64-apple-ios; target=arm64-apple-ios16.0
    host="$app"
    ext="$app/PlugIns/Tunnel.appex"
    flags+=(-parse-as-library -Xlinker -e -Xlinker _NSExtensionMain)
fi
cargo build --locked --manifest-path Bridge/Cargo.toml --target "$rust"
mkdir -p "$host" "$ext"
sdkroot=$(xcrun --sdk "$sdk" --show-sdk-path)
swift=(xcrun --sdk "$sdk" swiftc -sdk "$sdkroot" -target "$target" -swift-version 5
       -Xlinker -no_adhoc_codesign -Xlinker -dead_strip)
xcrun --sdk "$sdk" clang -target "$target" -isysroot "$sdkroot" -fapplication-extension \
    -Wall -Wextra -c Tunnel/DNS.c -o "$out/DNS.o"
"${swift[@]}" "${flags[@]}" -module-name Tunnel -import-objc-header Tunnel/Bridge.h \
    "${sources[@]}" "$out/DNS.o" "$CARGO_TARGET_DIR/$rust/debug/libws2tcp_apple.a" \
    -framework NetworkExtension -framework Security -framework SystemConfiguration \
    -lresolv -o "$ext/Tunnel"
"${swift[@]}" -parse-as-library -module-name WS2TCP -framework NetworkExtension \
    Host/TunnelApp.swift -o "$host/ws2tcp"
python3 package.py "$platform" "$bundle" "$host" "$ext"
plutil -lint "$out/Host.entitlements" "$out/Tunnel.entitlements"
if [[ $platform == macos ]]; then
    plutil -lint "$host/../Info.plist" "$ext/../Info.plist"
else
    plutil -lint "$host/Info.plist" "$ext/Info.plist"
fi

xcrun nm "$ext/Tunnel" > "$out/tunnel-symbols.txt"
grep -q ' T _ws_packet_run$' "$out/tunnel-symbols.txt"
if [[ $platform == ios ]]; then
    grep -q ' U _NSExtensionMain$' "$out/tunnel-symbols.txt"
else
    grep -q 'startSystemExtensionMode' "$out/tunnel-symbols.txt"
fi
for binary in "$host/ws2tcp" "$ext/Tunnel"; do
    xcrun lipo -verify_arch arm64 "$binary"
    if codesign -d "$binary" 2>/dev/null; then
        echo "Unexpected signature on $binary" >&2; exit 1
    fi
    xcrun vtool -show-build "$binary"
done
echo "Built unsigned $app"
