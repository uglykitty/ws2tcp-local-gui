import SwiftUI
import NetworkExtension
#if os(macOS)
import SystemExtensions
#endif

@main
struct TunnelApp: App {
    @StateObject private var model = TunnelModel()

    var body: some Scene {
        WindowGroup {
            Form {
                Section("Gateway") {
                    TextField("wss://host/tunnel", text: $model.gateway)
                        .autocorrectionDisabled()
                        #if os(iOS)
                        .textInputAutocapitalization(.never)
                        .keyboardType(.URL)
                        #endif
                    TextField("Username (optional)", text: $model.username)
                        .autocorrectionDisabled()
                        #if os(iOS)
                        .textInputAutocapitalization(.never)
                        #endif
                    SecureField("Password", text: $model.password)
                    Picker("Routing", selection: $model.mode) {
                        Text("Auto").tag("auto")
                        Text("Global").tag("global")
                    }.pickerStyle(.segmented)
                }.disabled(model.busy || model.active)

                Section("VPN") {
                    Text(model.message ?? model.status)
                    Button(model.active ? "Disconnect" : "Connect") {
                        if model.active { model.disconnect() } else { model.connect() }
                    }.disabled(model.busy)
                }
            }
            .formStyle(.grouped)
            #if os(macOS)
            .frame(minWidth: 440, minHeight: 360)
            #endif
            .task { await model.load() }
            .onReceive(NotificationCenter.default.publisher(for: .NEVPNStatusDidChange)
                .receive(on: DispatchQueue.main)) { _ in model.refresh() }
        }
    }
}

@MainActor
final class TunnelModel: NSObject, ObservableObject {
    @Published var gateway = ""
    @Published var username = ""
    @Published var password = ""
    @Published var mode = "auto"
    @Published var message: String?
    @Published var busy = true
    @Published private(set) var connectionStatus: NEVPNStatus = .invalid
    private var manager = NETunnelProviderManager()
    private var loaded = false
    private let providerID = Bundle.main.bundleIdentifier! + ".tunnel"

    var active: Bool {
        [.connecting, .connected, .reasserting, .disconnecting].contains(connectionStatus)
    }
    var status: String {
        switch connectionStatus {
        case .connected: return "Connected"
        case .connecting: return "Connecting…"
        case .disconnecting: return "Disconnecting…"
        case .reasserting: return "Reconnecting…"
        default: return "Disconnected"
        }
    }

    func refresh() { connectionStatus = manager.connection.status }

    func load() async {
        guard !loaded else { return }
        loaded = true
        defer { busy = false }
        do {
            let managers = try await NETunnelProviderManager.loadAllFromPreferences()
            if let saved = managers.first(where: {
                ($0.protocolConfiguration as? NETunnelProviderProtocol)?.providerBundleIdentifier == providerID
            }), let config = saved.protocolConfiguration as? NETunnelProviderProtocol {
                manager = saved
                gateway = config.serverAddress ?? ""
                mode = config.providerConfiguration?["mode"] as? String ?? "auto"
            }
            refresh()
        } catch { message = error.localizedDescription }
    }

    func disconnect() {
        message = nil
        manager.connection.stopVPNTunnel()
        refresh()
    }

    func connect() {
        guard gateway.hasPrefix("wss://"), let url = URL(string: gateway),
              let host = url.host, !host.isEmpty, url.user == nil, url.password == nil,
              url.query == nil, url.fragment == nil else {
            message = "Enter a wss:// gateway without credentials, query or fragment."
            return
        }
        guard !username.contains(":"), username.isEmpty == password.isEmpty else {
            message = "Enter both username and password, or leave both empty."
            return
        }
        busy = true
        message = nil
        #if os(macOS)
        let request = OSSystemExtensionRequest.activationRequest(forExtensionWithIdentifier: providerID, queue: .main)
        request.delegate = self
        OSSystemExtensionManager.shared.submitRequest(request)
        #else
        start()
        #endif
    }

    private func start() {
        Task {
            defer { busy = false }
            let config = NETunnelProviderProtocol()
            config.providerBundleIdentifier = providerID
            config.serverAddress = gateway
            config.providerConfiguration = ["mode": mode, "requiresLogin": !username.isEmpty]
            manager.protocolConfiguration = config
            manager.localizedDescription = "ws2tcp"
            manager.isEnabled = true
            do {
                try await manager.saveToPreferences()
                try await manager.loadFromPreferences()
                // Only pass credentials to the exact profile the user selected.
                guard let saved = manager.protocolConfiguration as? NETunnelProviderProtocol,
                      saved.providerBundleIdentifier == providerID, saved.serverAddress == gateway else {
                    message = "The VPN configuration changed. Reopen the app and try again."
                    return
                }
                var options: [String: NSObject] = [:]
                if !username.isEmpty { options["credentials"] = "\(username):\(password)" as NSString }
                try manager.connection.startVPNTunnel(options: options)
                password = ""
                message = nil
                refresh()
            } catch { message = error.localizedDescription }
        }
    }
}

#if os(macOS)
extension TunnelModel: @preconcurrency OSSystemExtensionRequestDelegate {
    func requestNeedsUserApproval(_ request: OSSystemExtensionRequest) {
        message = "Allow the network extension in System Settings."
    }

    func request(_ request: OSSystemExtensionRequest, didFinishWithResult result: OSSystemExtensionRequest.Result) {
        if result == .completed { start() }
        else { busy = false; message = "Restart your Mac to finish activating the extension." }
    }

    func request(_ request: OSSystemExtensionRequest, didFailWithError error: Error) {
        busy = false
        message = error.localizedDescription
    }

    func request(_ request: OSSystemExtensionRequest, actionForReplacingExtension old: OSSystemExtensionProperties,
                 withExtension new: OSSystemExtensionProperties) -> OSSystemExtensionRequest.ReplacementAction {
        .replace
    }
}
#endif
