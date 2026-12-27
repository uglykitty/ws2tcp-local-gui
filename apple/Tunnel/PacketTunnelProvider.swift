import Foundation
import NetworkExtension

private enum TunnelError: Error { case configuration, noResolver, engine, cancelled, busy }

// A worker retains this object during ws_packet_run. All lifecycle changes
// and input submission are serialized on the main queue. The output callback
// copies the Rust slice before returning and never waits on the main queue.
private final class SessionWorker {
    let handle = ws_packet_new()!
    let flow: NEPacketTunnelFlow
    let global: Bool
    weak var provider: PacketTunnelProvider?

    init(_ owner: PacketTunnelProvider, global: Bool) {
        provider = owner
        flow = owner.packetFlow
        self.global = global
    }

    deinit { ws_packet_free(handle) }

    func run(gateway: String, credentials: String) {
        var dns = [UInt8](repeating: 0, count: 16)
        var scope: UInt32 = 0
        let family = ws_system_dns(&dns, &scope)
        guard family != 0 else {
            DispatchQueue.main.async { self.provider?.ended(self, error: .noResolver) }
            return
        }
        let ok = ws_packet_run(handle, gateway, credentials, global, dns, family, scope,
                               Unmanaged.passUnretained(self).toOpaque(), { context in
            let worker = Unmanaged<SessionWorker>.fromOpaque(context!).takeUnretainedValue()
            DispatchQueue.main.async { worker.provider?.ready(worker) }
        }, { context, bytes, count in
            guard let bytes, count > 0 else { return false }
            let worker = Unmanaged<SessionWorker>.fromOpaque(context!).takeUnretainedValue()
            let proto: Int32
            switch bytes[0] >> 4 {
            case 4: proto = AF_INET
            case 6: proto = AF_INET6
            default: return false
            }
            return autoreleasepool {
                worker.flow.writePackets([Data(bytes: bytes, count: count)],
                                         withProtocols: [NSNumber(value: proto)])
            }
        })
        DispatchQueue.main.async { self.provider?.ended(self, error: ok ? .cancelled : .engine) }
    }
}

final class PacketTunnelProvider: NEPacketTunnelProvider {
    private var current: SessionWorker?
    private var starting: ((Error?) -> Void)?
    private var stopping = false
    private var stopHandlers: [() -> Void] = []

    override func startTunnel(options: [String: NSObject]?,
                              completionHandler: @escaping (Error?) -> Void) {
        guard let config = protocolConfiguration as? NETunnelProviderProtocol,
              let gateway = config.serverAddress, let url = URL(string: gateway),
              url.scheme == "wss", let host = url.host, !host.isEmpty,
              url.user == nil, url.password == nil, url.query == nil, url.fragment == nil,
              let mode = config.providerConfiguration?["mode"] as? String,
              ["auto", "global"].contains(mode) else {
            completionHandler(TunnelError.configuration)
            return
        }
        let credentials = options?["credentials"] as? String ?? ""
        if config.providerConfiguration?["requiresLogin"] as? Bool == true && credentials.isEmpty {
            completionHandler(TunnelError.configuration)
            return
        }
        DispatchQueue.main.async {
            guard self.current == nil else { completionHandler(TunnelError.busy); return }
            let worker = SessionWorker(self, global: mode == "global")
            self.current = worker
            self.starting = completionHandler
            DispatchQueue.global(qos: .userInitiated).async {
                worker.run(gateway: gateway, credentials: credentials)
            }
        }
    }

    fileprivate func ready(_ worker: SessionWorker) {
        guard current === worker, !stopping else { return }
        let settings = NEPacketTunnelNetworkSettings(tunnelRemoteAddress: "198.18.0.2")
        settings.mtu = 1500
        let v4 = NEIPv4Settings(addresses: ["198.18.0.1"], subnetMasks: ["255.255.255.255"])
        let v6 = NEIPv6Settings(addresses: ["fd53:7773:3274::1"], networkPrefixLengths: [128])
        v4.includedRoutes = worker.global ? [.default()] :
            [NEIPv4Route(destinationAddress: "198.18.0.0", subnetMask: "255.254.0.0")]
        v6.includedRoutes = worker.global ? [.default()] :
            [NEIPv6Route(destinationAddress: "fd53:7773:3274::", networkPrefixLength: 111)]
        settings.ipv4Settings = v4
        settings.ipv6Settings = v6
        let dns = NEDNSSettings(servers: ["198.18.0.2"])
        dns.matchDomains = [""]
        settings.dnsSettings = dns
        setTunnelNetworkSettings(settings) { error in
            DispatchQueue.main.async {
                guard self.current === worker, !self.stopping else { return }
                let started = self.starting
                self.starting = nil
                if error != nil {
                    self.stopping = true
                    ws_packet_stop(worker.handle)
                } else {
                    self.read(worker)
                }
                started?(error)
            }
        }
    }

    private func read(_ worker: SessionWorker) {
        worker.flow.readPackets { [weak self, weak worker] packets, _ in
            DispatchQueue.main.async {
                guard let self, let worker, self.current === worker, !self.stopping else { return }
                for packet in packets {
                    packet.withUnsafeBytes {
                        ws_packet_push(worker.handle, $0.bindMemory(to: UInt8.self).baseAddress, $0.count)
                    }
                }
                self.read(worker)
            }
        }
    }

    override func stopTunnel(with reason: NEProviderStopReason, completionHandler: @escaping () -> Void) {
        DispatchQueue.main.async {
            guard let worker = self.current else { completionHandler(); return }
            self.stopping = true
            self.stopHandlers.append(completionHandler)
            ws_packet_stop(worker.handle)
        }
    }

    fileprivate func ended(_ worker: SessionWorker, error: TunnelError) {
        guard current === worker else { return }
        current = nil
        let started = starting
        let requested = stopping
        let stopped = stopHandlers
        starting = nil
        stopping = false
        stopHandlers.removeAll()
        if let started { started(error) }
        else if !requested { cancelTunnelWithError(error) }
        stopped.forEach { $0() }
    }
}
