# Changelog

All notable changes to this project are documented here, generated with
[git-cliff](https://git-cliff.org) from [Conventional Commits](https://www.conventionalcommits.org)
commit messages. Commits made before this file existed are grouped
best-effort under "Other".
<!-- git-cliff: end of header -->
## [0.16.0] - 2027-01-02

### 🚀 Features

- Add direct routing alongside auto and global, configurable connection timeout and TUN Fake-IP address family.
- Add opt-in domain learning with gateway retries, local observations, candidate export and history clearing. Custom rules remain under manual control.
- Assign Fake-IP addresses to eligible domains in all TUN modes and select routes when flows start.
- Include request IDs and targets in GUI logs when available.

## [0.15.0] - 2026-12-31

### 🚀 Features

- *(docs)* Add DNS split flow diagram
- *(tun)* Use ws2tcp-local-ffi 0.10.0 for TUN stream closure handling and Fake-IP family filtering

## [0.14.0] - 2026-12-27

### 🚀 Features

- *(apple)* Add macOS and iOS VPN hosts, packet tunnel extensions and unsigned builds

### 🐛 Bug Fixes

- *(tun)* Preserve Linux system routes for real IPs in auto mode

## [0.13.0] - 2026-12-27

### 🚀 Features

- *(tun)* Enable DNS interception and Fake-IP automatically and remove both checkboxes

## [0.12.0] - 2026-12-26

### 🚀 Features

- *(tun)* Use Fake-IP only for proxy rules and keep direct traffic on Windows system routes in auto mode
- *(gui)* Restore system proxy preferences when disabling TUN and limit the log to 5,000 lines
- *(dns)* Show intercepted domains, record types, addresses, response status, source and latency in the GUI log

## [0.11.2] - 2026-12-26

### Features

- Detect system DNS automatically before starting TUN. Fake-IP enables DNS interception.
- Configure dual-stack TUN, DNS interception and Fake-IP on Linux and Windows.
- Windows installers bundle Wintun and a demand-start TUN service. Use the
  default Program Files location. Approve installation on first TUN start
  or manage the service in Settings. The GUI runs without elevation.
- The service releases routes and exits when the GUI disconnects. The
  installing Windows account can request system-wide TUN sessions.

## [0.10.2] - 2026-12-26

### 🐛 Bug Fixes

- SOCKS5 UDP forwarding now works for LAN clients. The relay uses the interface reached by the TCP connection and accepts datagrams only from the associated client.

## [0.10.1] - 2026-10-20

### 🚀 Features

- *(update)* Read the x64 download URL from windows_x64_url
- *(ui)* Add countdown to the close prompt
- *(windows)* Name the x64 installer win-x64 to match win-arm64

## [0.10.0] - 2026-10-19

### 🚀 Features

- *(windows)* Add arm64 installer build and update channel

### 💼 Other

- Update ws2tcp-local to v0.11.0

## [0.9.0] - 2026-10-16

### 🚀 Features

- *(wsl)* Separate menu items for the components and a distribution

### 🐛 Bug Fixes

- *(wsl)* Install WSL in two explicit stages, detect the state from the registry

### 📚 Documentation

- *(wsl)* Record how the WSL install state is detected
- *(wsl)* Describe the two install menu items and the predefined list

### 💼 Other

- Require the ws2tcp-local-ffi submodule, no crates.io fallback
- *(wsl)* Translate the install WSL messages into Chinese
- *(wsl)* Translate the rest of the WSL menu and prompts
- *(wsl)* Translate the split install menu and the distribution choice

## [0.8.0] - 2026-10-12

### 🚀 Features

- *(settings)* Set the gfwlist URLs, one per line

### 💼 Other

- Update ws2tcp-local to 0.10.0
- Update ws2tcp-local-ffi to 0.8.0

## [0.7.1] - 2026-10-10

### 🚜 Refactor

- Keep the HTTP/3 mode as one setting, for ws2tcp-local-ffi 0.7.0

### 💼 Other

- Update ws2tcp-local to 0.8.0
- Update ws2tcp-local-ffi to 0.7.0
- Update ws2tcp-local to 0.9.0

## [0.7.0] - 2026-10-10

### 🚀 Features

- Change the HTTP/3 mode from a drop-down, also while running

### 💼 Other

- Update ws2tcp-local
- Update ws2tcp-local to 0.7.0
- Update ws2tcp-local-ffi to 0.6.0

## [0.6.0] - 2026-10-10

### 🚀 Features

- Add an HTTP/3 only option to the settings

### 💼 Other

- Update ws2tcp-local to 0.6.0

## [0.5.2] - 2026-10-10

### 💼 Other

- Update ws2tcp-local-ffi to 0.4.1
- Update ws2tcp-local to 0.5.2

## [0.5.1] - 2026-10-10

### ⚙️ Miscellaneous Tasks

- Publish latest.json into the releases directory

### 💼 Other

- Update ws2tcp-local to 0.5.1

## [0.5.0] - 2026-10-08

### 🚀 Features

- *(settings)* Add an option to use HTTP/3 (QUIC) to the gateway

### 🐛 Bug Fixes

- *(build)* Declare the Cargo-built FFI libraries as byproducts

### ⚙️ Miscellaneous Tasks

- Check out core through the CLI and FFI submodules
- Disable the macOS jobs until signing keys are available

### 💼 Other

- Vendor ws2tcp-local and ws2tcp-local-ffi as git submodules
- Update ws2tcp-local-ffi to 0.4.0

## [0.4.0] - 2026-09-21

### 🚀 Features

- *(rules)* Edit, import and export custom rules in the app

## [0.3.1] - 2026-09-21

### 🚀 Features

- *(tray)* Show whether the proxy is running on the tray icon

### 🐛 Bug Fixes

- *(settings)* Send update checks and downloads through the upstream proxy

## [0.3.0] - 2026-09-21

### 🚀 Features

- *(settings)* Connect to the gateway through an upstream proxy

## [0.2.2] - 2026-09-21

### 🐛 Bug Fixes

- *(wsl)* Prompt to restart Windows now or later after installing WSL

## [0.2.1] - 2026-09-21

### 🚀 Features

- *(update)* Check for updates on startup and offer to upgrade at once

## [0.2.0] - 2026-09-20

### 🚀 Features

- *(auth)* [**breaking**] Choose the authentication method, token is the new default

## [0.1.1] - 2026-09-20

### 💼 Other

- *(package)* Prefix installer and DMG file names with ws2tcp-local-gui

## [0.1.0] - 2026-09-20

### 💼 Other

- Initial commit

