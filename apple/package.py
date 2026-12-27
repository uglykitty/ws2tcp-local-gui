"""Write build-only bundle metadata and separate signing templates."""
import plistlib
import sys
from pathlib import Path

platform, bundle, host, extension = sys.argv[1:]
mac = platform == "macos"
out = Path("build", platform)
point = "com.apple.networkextension.packet-tunnel"
provider = "Tunnel.PacketTunnelProvider"


def write(path, obj):
    with path.open("wb") as file:
        plistlib.dump(obj, file)


def info(directory, executable, identifier, kind):
    path = Path(directory)
    data = dict(CFBundleExecutable=executable, CFBundleIdentifier=identifier,
                CFBundleName=executable, CFBundlePackageType=kind,
                CFBundleShortVersionString="0.1.0", CFBundleVersion="1",
                CFBundleInfoDictionaryVersion="6.0")
    if mac:
        data["LSMinimumSystemVersion"] = "13.0"
    else:
        data.update(MinimumOSVersion="16.0", UIDeviceFamily=[1, 2],
                    CFBundleSupportedPlatforms=["iPhoneOS"])
    if kind == "APPL":
        if mac:
            data["NSSystemExtensionUsageDescription"] = "Route VPN traffic through the ws2tcp packet tunnel."
        else:
            data["UILaunchScreen"] = {}
    elif mac:
        data["NetworkExtension"] = dict(
            NEMachServiceName="$(TeamIdentifierPrefix)" + identifier,
            NEProviderClasses={point: provider})
    else:
        data["NSExtension"] = dict(NSExtensionPointIdentifier=point,
                                   NSExtensionPrincipalClass=provider)
    write((path.parent if mac else path) / "Info.plist", data)


info(host, "ws2tcp", bundle, "APPL")
info(extension, "Tunnel", bundle + ".tunnel", "SYSX" if mac else "XPC!")
entitlement = "com.apple.developer.networking.networkextension"
value = "packet-tunnel-provider" + ("-systemextension" if mac else "")
app = {entitlement: [value]}
tunnel = {entitlement: [value]}
if mac:
    app["com.apple.developer.system-extension.install"] = True
    tunnel["com.apple.security.app-sandbox"] = True
    tunnel["com.apple.security.network.client"] = True
write(out / "Host.entitlements", app)
write(out / "Tunnel.entitlements", tunnel)
