# Apple Packet Tunnel

This build produces a separate SwiftUI host and a Network Extension. It leaves
the Qt desktop client and its system proxy settings unchanged. The host uses
NETunnelProviderManager to save the gateway and routing mode. It passes optional
login credentials in the start options, so a profile requiring credentials
must be started from this app. Use a wss:// gateway without embedded secrets.

## Unsigned ARM64 build

Use a Mac with Xcode, the macOS and iPhoneOS SDKs, Python 3, CMake and Rust
stable. The build uses the Core source under
`ws2tcp-local-ffi/ws2tcp-local-core` with the `apple-tun` feature.

```sh
rustup target add aarch64-apple-darwin aarch64-apple-ios
./apple/build.sh
```

Pass `macos` or `ios` to build one platform. The script invokes Cargo and
Xcode's clang and swiftc directly. It checks the ARM64 executables, the Rust
bridge and extension entry points, the property lists and the absence of code
signatures. It never launches the apps or registers a VPN.

| Output | Minimum OS | Embedded extension |
| --- | --- | --- |
| `apple/build/macos/ws2tcp.app` | macOS 13 | System Extension in Contents/Library/SystemExtensions |
| `apple/build/ios/ws2tcp.app` | iOS 16 on device | Packet Tunnel app extension in PlugIns |

The entitlements beside each app are templates. These bundles have no
provisioning profiles and cannot be installed as working VPNs. For a future
signed build, register the app and provider IDs, configure the Network
Extensions capability and matching profiles, resolve the TeamIdentifierPrefix
in the macOS Mach service name, and sign the embedded extension and host.
The macOS host also needs permission to install system extensions.

## Packet path

The provider snapshots the system resolver before changing network settings.
The Rust bridge runs the shared gateway and DNS logic on a worker thread
without opening HTTP or SOCKS listeners. A bounded channel accepts IP packets
from NEPacketTunnelFlow. The output callback copies each response into the
appropriate IPv4 or IPv6 packet flow. Cancellation also covers startup.

Auto mode includes the two Fake-IP pools and uses the existing routing rules.
Global mode includes both default routes. The provider sends DNS to 198.18.0.2
in both modes. Disconnect before changing modes. The resolver snapshot is
per session, so reconnect after a network change. Signing, system approval,
packet forwarding, DNS behavior and device memory use require runtime testing.
