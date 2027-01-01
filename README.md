# ws2tcp-local Qt GUI

This is a Qt Widgets GUI that calls the `ws2tcp-local-ffi` C ABI layer.
The GUI stores user settings with `QSettings` and loads them automatically on
the next startup.

For the separate unsigned macOS and iOS Packet Tunnel builds, see the
[Apple VPN build guide](apple/README.md).

### Dual-stack TUN (Windows and Linux)

Check **Enable TUN** before pressing **Start**. HTTP and optional SOCKS5 listeners
remain available. On Windows, enabling TUN clears **Set system proxy**.
You can check it again to use both. Disabling TUN restores your previous
selection, even after restarting the GUI. Use **global** to send
captured traffic to the Router, **auto** for rule-based forwarding, or **direct** to bypass the gateway. Stop
the proxy before editing the TUN options.

- On Windows, use the default installation folder under Program Files.
  Start the GUI normally. The first TUN start offers to install a manual-start
  Windows service with UAC approval. Cancel to leave it uninstalled.
  Settings also allows installation and removal while stopped. Uninstalling
  the application removes the service, so upgrades that uninstall first
  require approval again.
- The service grants the installing account access to system-wide TUN traffic.
  Any process running as that account can request a session. One local session
  is allowed at a time. The service manages Wintun, routes and packet I/O.
  Credentials and proxy logic stay in the GUI. Closing the pipe on stop or
  process exit releases the adapter and stops the service. To switch accounts,
  uninstall the service and install it from the other account.
  More-specific routes such as the local LAN keep their existing path.
  Stop before switching networks. In **auto** mode, Wintun
  captures only `198.18.0.0/15` and `fd53:7773:3274::/111`. The DNS peer
  is inside the IPv4 range. Real IPs follow normal Windows routing without
  entering the GUI or service. Switching to **global** adds split default
  routes and exceptions for the gateway and DNS upstream. Switching back
  removes them when auto rules finish loading.
- Linux requires access to `/dev/net/tun` and `CAP_NET_ADMIN`. All programs
  with the GUI's UID bypass capture. Use a separate account for traffic to
  be captured.
- TUN automatically enables DNS interception and Fake-IP in all modes.
  It uses the first valid system DNS server at startup. Client DNS packets must enter TUN,
  for example by targeting `198.18.0.2` with the default interface addresses.
  On Linux, auto mode routes only the two Fake-IP pools through TUN. Real IPs follow system routes, including WireGuard and LAN routes.
  On Windows, interception sets the temporary Wintun adapter’s DNS to
  `198.18.0.2` and prefers it with interface metric 1. Physical adapter DNS
  settings are unchanged. Explicit queries to the original upstream still bypass
  TUN. Linux DNS settings are unchanged.
- Intercepted A/AAAA queries for eligible domains receive synthetic addresses
  according to the TUN Fake-IP family in Settings. Gateway, upstream proxy
  and localhost names are excluded. Routing is decided when each TCP or UDP
  flow starts. Direct connections use the original DNS resolver. Settings
  also lets you adjust the connection timeout (default 10 seconds).

### Domain learning

While stopped, select **auto**, open **Domain learning...** and enable learning
(off by default). Review the retry option, timeouts, thresholds and retention
before starting. Eligible direct TCP connection failures can trigger one
gateway retry before application data is sent. This can disclose unresolved
names to the gateway. UDP flows do not contribute to learning.

Open **Observations** while running to refresh results, clear history or
export candidate domains. Records in `learned-domains.json` next to custom
rules include domains, ports, timestamps and outcomes. Review the export
before adding domains to custom rules manually.

The GUI shows up to 5,000 log lines. Intercepted DNS queries include domain
names, record types, response status, up to eight IP addresses, source,
transport and elapsed time. Review domains and addresses before sharing logs.

For Windows builds use `-DWS2TCP_BUNDLE_WINTUN=ON`. The build verifies the
official [Wintun](https://www.wintun.net/) 0.14.1 archive and includes the
target DLL and license. Offline builds can also set
`-DWS2TCP_WINTUN_ARCHIVE=C:/path/to/wintun-0.14.1.zip`.

In a disposable VM, configure with `-DWS2TCP_BUILD_TUN_SMOKE=ON` and run
`tun-smoke` with TUN privileges and Qt Test available. The test uses isolated
settings and temporarily redirects the machine's traffic.

### System proxy

On Windows, enable **Set system proxy** to point the current user's WinINet
proxy at the configured local listener while ws2tcp-local is running. The
previous Windows proxy settings are restored when the proxy stops or the
application exits. A saved recovery record also allows the application to
restore settings after an unexpected exit, without overwriting proxy settings
that another program changed in the meantime.

On macOS, **Set system proxy** applies the local listener as the HTTP and HTTPS
proxy for each enabled network service. macOS may request administrator
authorization when applying or restoring network settings. The application
itself continues to run as the signed-in user. Existing per-service settings
are saved and restored, with the same unexpected-exit and ownership safeguards
as the Windows implementation.

On Windows and macOS the application checks for a newer release a few seconds
after startup. If one is found, it asks whether to update now: **Yes** downloads
the installer and starts it, **No** dismisses the prompt until the next launch,
and **Don't remind me again** turns the startup check off. The check can also
be switched off or on in **Settings** with **Check for updates on startup**, and
it can always be run manually from **Help > Check for Updates...**.

To send all outgoing connections through another proxy server, enter its URL under
**Settings > Upstream proxy** after ticking **Use upstream proxy**: `http://host:port`, `socks5h://host:port` (the
proxy resolves the gateway's hostname) or `socks5://host:port` (resolved
locally), optionally with `user:password@` credentials whose special characters
are percent-encoded. Untick the switch to connect directly; the URL is kept.
With the switch on, the tunnels, the startup gateway check and the token login,
the requests that a routing rule sends direct (which the proxy connects to for
you), the rule list downloads and the update checks and downloads all go
through it. Like the gateway
password, the URL is saved in plain text in the user's settings.

The system tray icon shows whether the proxy is running: a green dot while it
runs, grey when it is stopped and red when it stopped with an error. The
tooltip and the first line of the tray menu say the same in words, including
the address it listens on.

The main window's **Custom rules** row opens an editor for domains that always
go through the proxy. Write one domain per line: it also covers its
subdomains, blank lines and text after `#` are ignored, and IP addresses, ports
and wildcards are not supported (the editor counts such lines as ignored). While
there are no rules the editor shows the format and some examples as comments.
**Import...** reads a text file in the same format: if there are already rules
it asks whether to **Merge** (keep the current rules and add the new domains) or
**Replace** them, and **Export...** saves the editor's content to a file. The
rules are kept in the user's settings; the application writes them to a file in
its local data directory each time the proxy starts, so there is no file path to
choose. Editing is disabled while the proxy is running. A rules file path saved
by an earlier version is read into the editor on first launch.

## Build

The GUI uses the `ws2tcp-local-ffi` submodule and its nested
`ws2tcp-local-core` submodule. Clone with submodules, or initialize them
in an existing checkout:

```bash
git clone --recursive https://github.com/uglykitty/ws2tcp-local-gui.git
# or, in an existing checkout:
git submodule update --init --recursive
```

CMake builds the Rust FFI library with Cargo and links it into the GUI.
The [standalone CLI](https://github.com/uglykitty/ws2tcp-local) is available separately.

```bash
cmake -S . -B build
cmake --build build
cmake --install build --prefix target/install
```

For a release build:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
```

On Windows, CMake also creates a `package` target backed by CPack and NSIS.
The installer includes `ws2tcp-local-gui.exe` and the required MSVC runtime
DLLs. Build it with a release configuration to produce
the installer in the build directory. The installer offers options to create
a desktop shortcut and add the application directory to `PATH`. NSIS must be
installed and available to CPack:

```powershell
cmake -S . -B build-release
cmake --build build-release --config Release --target package
```

On macOS, the `package` target creates a GUI-only drag-and-drop DMG. The app
bundle contains the required Qt frameworks and plugins; the command-line
binary is intentionally not installed in the DMG:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --target package
```

### macOS signing and privileged helper

The macOS app contains a privileged helper that updates system proxy settings.
Both the app and the helper must be signed by the same Apple Developer team;
an ad-hoc signature cannot register the helper with `SMAppService`.

First confirm that macOS sees a valid code-signing identity:

```bash
security find-identity -v -p codesigning
```

An identity consists of a certificate and its matching private key. If an
Apple Development or Developer ID certificate is present in Keychain Access
but the command reports no valid identities, check that its private key is
also present and install the current Apple Worldwide Developer Relations
(WWDR) intermediate certificate from the Apple Developer certificate page.

For local development, configure CMake with an **Apple Development** identity.
Use the complete identity name printed by `security find-identity`:

```bash
cmake -S . -B build-release \
  -DCMAKE_BUILD_TYPE=Release \
  -DWS2TCP_MACOS_SIGNING_IDENTITY="Apple Development: NAME (TEAM_ID)"
cmake --build build-release
cmake --install build-release --prefix "$PWD/target/install"
```

The install step is required: it deploys the Qt frameworks and Cocoa platform
plugin into the app before signing the nested code, privileged helper, and
outer bundle in the correct order. Do not distribute or install
`build-release/ws2tcp-local.app` directly; that build-tree bundle can still
refer to Homebrew Qt libraries and its temporary path can become part of the
helper registration.

Verify and install the resulting bundle:

```bash
codesign --verify --deep --strict --verbose=2 \
  target/install/ws2tcp-local.app
codesign -d --verbose=4 target/install/ws2tcp-local.app

ditto target/install/ws2tcp-local.app /Applications/ws2tcp-local.app
open /Applications/ws2tcp-local.app
```

On first use of **Set system proxy**, approve `ws2tcp-local` in **System
Settings > General > Login Items > Allow in the Background**, then retry the
operation. Always run the installed `/Applications` copy when testing the
privileged helper. Rebuilding, re-signing, or moving an already registered app
changes its code identity or path and can require the helper to be registered
and approved again.

Public releases should sign the app with a **Developer ID Application**
certificate, enable the hardened runtime and secure timestamp, and submit the
resulting DMG with `xcrun notarytool` before stapling its notarization ticket.

## GitHub Actions

`build.yml` builds Windows x64, Windows arm64 and macOS arm64 packages for pushes to `main`,
pull requests, and manual runs. `release.yml` runs for `v*` tags, notarizes the
macOS package, and publishes the Windows installers and macOS DMG together in a
single GitHub Release.

Configure these repository Actions secrets before pushing a release tag:

- `MACOS_CERTIFICATE_P12`: base64-encoded Developer ID Application `.p12`
- `MACOS_CERTIFICATE_PASSWORD`: password used when exporting the `.p12`
- `MACOS_SIGNING_IDENTITY`: full `Developer ID Application: ... (TEAM_ID)` name
- `APPLE_ID`: Apple Developer account email
- `APPLE_APP_PASSWORD`: app-specific password used by `notarytool`
- `APPLE_TEAM_ID`: Apple Developer team ID

To build the FFI crate from another checkout, pass its path:

```bash
cmake -S . -B build \
  -DWS2TCP_LOCAL_FFI_SOURCE_DIR=/path/to/ws2tcp-local-ffi \
  -DWS2TCP_LOCAL_FFI_INCLUDE_DIR=/path/to/ws2tcp-local-ffi/include
cmake --build build
```

You can still use a prebuilt static FFI library by passing its path:

```bash
cmake -S . -B build \
  -DWS2TCP_LOCAL_FFI_AUTO_BUILD=OFF \
  -DWS2TCP_LOCAL_FFI_LIBRARY="$PWD/ws2tcp-local-ffi/target/debug/libws2tcp_local_ffi.a"
cmake --build build
cmake --install build --prefix target/install
```

On macOS and MinGW use `libws2tcp_local_ffi.a`. With MSVC,
`WS2TCP_LOCAL_FFI_LIBRARY` must point to `ws2tcp_local_ffi.lib`. The FFI is
linked into the executable, so `ws2tcp_local_ffi.dll` is no longer deployed.
The install step still runs Qt's deployment logic on Windows, including the
`qwindows` platform plugin.

## Commit messages

Commit subjects follow [Conventional Commits](https://www.conventionalcommits.org)
(`feat:`, `fix:`, `refactor:`, `chore:`, `ci:`, `docs:`, ...; add a scope like
`feat(proxy): ...` when it helps). [CHANGELOG.md](CHANGELOG.md) is generated
from these subjects by [git-cliff](https://git-cliff.org) (config in
`cliff.toml`), which groups each release by commit type. Commits that don't
follow the convention still show up, just bucketed under "Other".

## Releasing

1. Bump the version in `CMakeLists.txt` (`project(ws2tcp-local-gui VERSION
   x.y.z ...)`).
2. Regenerate the changelog and fold the new section into `CHANGELOG.md`:
   ```bash
   git-cliff --tag vx.y.z --unreleased --prepend CHANGELOG.md
   ```
3. Commit both files, e.g. `git commit -am "Release vx.y.z"`.
4. Tag and push:
   ```bash
   git tag vx.y.z
   git push origin main
   git push origin vx.y.z
   ```
   Pushing the tag triggers `release.yml`, which builds the Windows and
   macOS packages and publishes a GitHub Release. The release body is the
   `CHANGES.md` that `release.yml` generates from the same `cliff.toml`
   for just that tag — no need to write it by hand.
