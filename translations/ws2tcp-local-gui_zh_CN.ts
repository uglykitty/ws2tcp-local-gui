<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_CN" sourcelanguage="en_US">
<context>
    <name>CustomRules</name>
    <message>
        <source># Custom routing rules: these domains always go through the proxy.</source>
        <translation># 自定义路由规则:这些域名始终走代理。</translation>
    </message>
    <message>
        <source># Write one domain per line. A domain also covers its subdomains, so</source>
        <translation># 每行写一个域名。域名同时涵盖其子域名,所以</translation>
    </message>
    <message>
        <source># example.com matches www.example.com and api.example.com too.</source>
        <translation># example.com 也会匹配 www.example.com 和 api.example.com。</translation>
    </message>
    <message>
        <source># Blank lines, and anything after a # on a line, are ignored.</source>
        <translation># 空行以及每行 # 之后的内容都会被忽略。</translation>
    </message>
    <message>
        <source># IP addresses, ports and wildcards are not supported.</source>
        <translation># 不支持 IP 地址、端口和通配符。</translation>
    </message>
    <message>
        <source># Examples (delete the leading # to turn one on):</source>
        <translation># 示例(删除开头的 # 即可启用):</translation>
    </message>
</context>
<context>
    <name>MainWindow</name>
    <message>
        <source>Could not update the Windows TUN service.</source>
        <translation>无法安装或卸载 Windows TUN 服务。</translation>
    </message>
    <message>
        <source>Install the application and Wintun in the default Program Files location first.</source>
        <translation>请先将应用程序和 Wintun 安装到 Program Files 下的默认位置。</translation>
    </message>
    <message>
        <source>Uninstall</source>
        <translation>卸载</translation>
    </message>
    <message>
        <source>Install</source>
        <translation>安装</translation>
    </message>
    <message>
        <source>Install and start</source>
        <translation>安装并启动</translation>
    </message>
    <message>
        <source>Remove the TUN service for this computer?</source>
        <translation>要从此计算机中移除 TUN 服务吗？</translation>
    </message>
    <message>
        <source>Allow this Windows account to route system traffic through TUN? Installation requires administrator approval. The service exits when TUN disconnects.</source>
        <translation>允许此 Windows 账户通过 TUN 接管系统流量吗？安装需要管理员授权，断开 TUN 后服务会自动退出。</translation>
    </message>
    <message>
        <source>Active</source>
        <translation>运行中</translation>
    </message>
    <message>
        <source>Stopped — Uninstall</source>
        <translation>已停止 — 卸载</translation>
    </message>
    <message>
        <source>Not installed — Install</source>
        <translation>未安装 — 安装</translation>
    </message>
    <message>
        <source>Windows TUN service</source>
        <translation>Windows TUN 服务</translation>
    </message>
    <message>
        <source>Cannot access the Windows TUN service.</source>
        <translation>无法访问 Windows TUN 服务。</translation>
    </message>
    <message>
        <source>First use requires administrator approval to install the TUN service.</source>
        <translation>首次使用需经管理员授权安装 TUN 服务。</translation>
    </message>
    <message>
        <source>Enable TUN</source>
        <translation>启用 TUN</translation>
    </message>
    <message>
        <source>Requires CAP_NET_ADMIN and access to /dev/net/tun.</source>
        <translation>需要 CAP_NET_ADMIN 权限及 /dev/net/tun 读写权限。</translation>
    </message>
    <message>
        <source>IPv4 / IPv6</source>
        <translation>IPv4 / IPv6</translation>
    </message>
    <message>
        <source>TUN active (IPv4 / IPv6)</source>
        <translation>TUN 已启用（IPv4 / IPv6）</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="114"/>
        <source>127.0.0.1:1080 (optional, blank disables SOCKS5)</source>
        <translation>127.0.0.1:1080(可选,留空则禁用 SOCKS5)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="121"/>
        <location filename="../src/MainWindow.cpp" line="252"/>
        <source>Show</source>
        <translation>显示</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="251"/>
        <source>Hide</source>
        <translation>隐藏</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="123"/>
        <location filename="../src/MainWindow.cpp" line="254"/>
        <source>Show password</source>
        <translation>显示密码</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="254"/>
        <source>Hide password</source>
        <translation>隐藏密码</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="150"/>
        <source>Listen</source>
        <translation>监听地址</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="151"/>
        <source>SOCKS5 listen</source>
        <translation>SOCKS5 监听地址</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="152"/>
        <source>Gateway</source>
        <translation>网关</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="153"/>
        <source>Username</source>
        <translation>用户名</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="154"/>
        <source>Password</source>
        <translation>密码</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="155"/>
        <source>Custom rules</source>
        <translation>自定义规则</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="156"/>
        <source>Proxy mode</source>
        <translation>代理模式</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="158"/>
        <location filename="../src/MainWindow.cpp" line="694"/>
        <source>Set system proxy</source>
        <translation>设置系统代理</translation>
    </message>
    <message>
        <source>Enabling TUN clears this option. You can turn it back on while TUN is enabled. Disabling TUN restores your previous choice.</source>
        <translation>开启 TUN 时会自动取消勾选此项。需要同时使用时，可手动重新勾选。关闭 TUN 后会恢复之前的选择。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="177"/>
        <source>&amp;Start</source>
        <translation>启动(&amp;S)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="178"/>
        <source>Start the proxy</source>
        <translation>启动代理</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="180"/>
        <source>S&amp;top</source>
        <translation>停止(&amp;T)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="181"/>
        <source>Stop the proxy</source>
        <translation>停止代理</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="182"/>
        <source>&amp;Settings</source>
        <translation>设置(&amp;E)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="183"/>
        <source>Open settings</source>
        <translation>打开设置</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="185"/>
        <source>Proxy</source>
        <translation>代理</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="192"/>
        <source>&amp;Proxy</source>
        <translation>代理(&amp;P)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="196"/>
        <source>E&amp;xit</source>
        <translation>退出(&amp;X)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="238"/>
        <source>&amp;Help</source>
        <translation>帮助(&amp;H)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="239"/>
        <source>&amp;About ws2tcp-local</source>
        <translation>关于 ws2tcp-local(&amp;A)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="272"/>
        <source>Failed to initialize Rust log callback</source>
        <translation>初始化 Rust 日志回调失败</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="281"/>
        <location filename="../src/MainWindow.cpp" line="348"/>
        <source>Failed to create ws2tcp handle</source>
        <translation>创建 ws2tcp 句柄失败</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="326"/>
        <source>Unable to restore the system proxy: %1</source>
        <translation>无法恢复系统代理:%1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="336"/>
        <source>Unable to clear user settings</source>
        <translation>无法清除用户设置</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="352"/>
        <source>Gateway is required</source>
        <translation>必须填写网关</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="361"/>
        <location filename="../src/MainWindow.cpp" line="929"/>
        <source>Starting %1</source>
        <translation>正在启动 %1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="362"/>
        <source>Started</source>
        <translation>已启动</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="369"/>
        <source>Start failed</source>
        <translation>启动失败</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="388"/>
        <location filename="../src/MainWindow.cpp" line="389"/>
        <location filename="../src/MainWindow.cpp" line="439"/>
        <location filename="../src/MainWindow.cpp" line="932"/>
        <source>Stopped</source>
        <translation>已停止</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="391"/>
        <source>Stop failed</source>
        <translation>停止失败</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="407"/>
        <source>Proxy mode changed to %1</source>
        <translation>代理模式已切换为 %1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="409"/>
        <source>Failed to change proxy mode</source>
        <translation>切换代理模式失败</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="415"/>
        <source>Unavailable</source>
        <translation>不可用</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="436"/>
        <source>Proxy stopped with error: %1</source>
        <translation>代理因错误停止:%1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="749"/>
        <source>The gateway rejected the username or password. Check the credentials and start again.</source>
        <translation>网关拒绝了用户名或密码,请检查凭据后重新启动。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="752"/>
        <source>The gateway is not available.

%1</source>
        <translation>网关不可用。

%1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="437"/>
        <location filename="../src/MainWindow.cpp" line="934"/>
        <source>Stopped with error</source>
        <translation>已停止(有错误)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="225"/>
        <location filename="../src/MainWindow.cpp" line="458"/>
        <source>Settings</source>
        <translation>设置</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="469"/>
        <source>Buffer size</source>
        <translation>缓冲区大小</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="475"/>
        <source>Rule refresh seconds</source>
        <translation>规则刷新间隔(秒)</translation>
    </message>
    <message>
        <source>Where to download the gfwlist from in auto proxy mode, one URL per line, tried in order until one works. URLs here replace the built-in ones, which are shown when the box is empty.</source>
        <translation>自动代理模式下下载 gfwlist 的地址，每行一个，按顺序尝试，直到有一个可用。这里填写的地址会替换内置地址；留空时显示的就是内置地址。</translation>
    </message>
    <message>
        <source>Use built-in</source>
        <translation>使用内置地址</translation>
    </message>
    <message>
        <source>gfwlist URLs</source>
        <translation>gfwlist 地址</translation>
    </message>
    <message>
        <source>%1 is not a gfwlist URL. Each line must be an http:// or https:// URL.</source>
        <translation>%1 不是有效的 gfwlist 地址。每行都必须是 http:// 或 https:// 开头的 URL。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="480"/>
        <source>Skip TLS certificate verification (insecure)</source>
        <translation>跳过 TLS 证书验证(不安全)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="484"/>
        <source>Ask every time</source>
        <translation>每次都询问</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="485"/>
        <source>Minimize to tray</source>
        <translation>最小化到托盘</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="486"/>
        <source>Exit application</source>
        <translation>退出应用程序</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="491"/>
        <source>When closing window</source>
        <translation>关闭窗口时</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="203"/>
        <source>&amp;Language</source>
        <translation>语言(&amp;L)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="226"/>
        <source>The language change will take effect after you restart ws2tcp-local.</source>
        <translation>语言更改将在重启 ws2tcp-local 后生效。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="524"/>
        <source>About ws2tcp-local</source>
        <translation>关于 ws2tcp-local</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="525"/>
        <source>&lt;h3&gt;ws2tcp-local&lt;/h3&gt;&lt;p&gt;&lt;b&gt;Version:&lt;/b&gt; %1&lt;/p&gt;&lt;p&gt;&lt;b&gt;Build time:&lt;/b&gt; %2&lt;/p&gt;&lt;p&gt;A Qt GUI for the ws2tcp-local WebSocket-to-TCP proxy.&lt;/p&gt;&lt;p&gt;&lt;b&gt;Repository:&lt;/b&gt; &lt;a href=&quot;https://github.com/uglykitty/ws2tcp-local-gui&quot;&gt;github.com/uglykitty/ws2tcp-local-gui&lt;/a&gt;&lt;br&gt;&lt;b&gt;Author:&lt;/b&gt; Guofang Wang&lt;br&gt;&lt;b&gt;Email:&lt;/b&gt; &lt;a href=&quot;mailto:lazysoez@gmail.com&quot;&gt;lazysoez@gmail.com&lt;/a&gt;&lt;/p&gt;</source>
        <translation>&lt;h3&gt;ws2tcp-local&lt;/h3&gt;&lt;p&gt;&lt;b&gt;版本:&lt;/b&gt; %1&lt;/p&gt;&lt;p&gt;&lt;b&gt;构建时间:&lt;/b&gt; %2&lt;/p&gt;&lt;p&gt;ws2tcp-local WebSocket 转 TCP 代理的 Qt 图形界面。&lt;/p&gt;&lt;p&gt;&lt;b&gt;代码仓库:&lt;/b&gt; &lt;a href=&quot;https://github.com/uglykitty/ws2tcp-local-gui&quot;&gt;github.com/uglykitty/ws2tcp-local-gui&lt;/a&gt;&lt;br&gt;&lt;b&gt;作者:&lt;/b&gt; Guofang Wang&lt;br&gt;&lt;b&gt;邮箱:&lt;/b&gt; &lt;a href=&quot;mailto:lazysoez@gmail.com&quot;&gt;lazysoez@gmail.com&lt;/a&gt;&lt;/p&gt;</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="588"/>
        <source>System proxy error: %1</source>
        <translation>系统代理出错:%1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="589"/>
        <source>Failed to update system proxy: %1</source>
        <translation>更新系统代理失败:%1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="592"/>
        <source>System proxy enabled</source>
        <translation>系统代理已启用</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="593"/>
        <source>System proxy disabled</source>
        <translation>系统代理已禁用</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="616"/>
        <source>Close ws2tcp-local</source>
        <translation>关闭 ws2tcp-local</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="617"/>
        <source>What should happen when the window is closed?</source>
        <translation>关闭窗口时应执行什么操作?</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="619"/>
        <source>Minimize to Tray</source>
        <translation>最小化到托盘</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="621"/>
        <source>Exit</source>
        <translation>退出</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1545"/>
        <source>Exit (%1)</source>
        <translation>退出（%1）</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="624"/>
        <source>Remember my choice</source>
        <translation>记住我的选择</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="685"/>
        <source>System tray is not available</source>
        <translation>系统托盘不可用</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="690"/>
        <location filename="../src/MainWindow.cpp" line="720"/>
        <source>Hide window</source>
        <translation>隐藏窗口</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="698"/>
        <source>Quit</source>
        <translation>退出</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="721"/>
        <source>Show window</source>
        <translation>显示窗口</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="855"/>
        <location filename="../src/MainWindow.cpp" line="873"/>
        <source>ws2tcp-local</source>
        <translation>ws2tcp-local</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="891"/>
        <source>System proxy enabled. The HTTP_PROXY, HTTPS_PROXY and ALL_PROXY user environment variables have also been set.

Already-open terminals and applications won&apos;t see them until you restart the terminal (or the app).</source>
        <translation>系统代理已启用。同时也设置了 HTTP_PROXY、HTTPS_PROXY 和 ALL_PROXY 用户环境变量。

已经打开的终端和应用程序在重启终端(或应用程序)之前不会看到这些变量。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="877"/>
        <source>Don&apos;t show this again</source>
        <translation>不再提示</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="919"/>
        <source>Running on %1</source>
        <translation>正在运行于 %1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="231"/>
        <source>&amp;Tools</source>
        <translation>工具(&amp;T)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="233"/>
        <source>Set WSL Networking to Mirrored</source>
        <translation>将 WSL 网络模式设为 Mirrored</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="901"/>
        <source>Failed to update .wslconfig: %1</source>
        <translation>更新 .wslconfig 失败:%1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="906"/>
        <source>WSL networking mode set to mirrored in .wslconfig.

Restart WSL (run &quot;wsl --shutdown&quot; in a terminal) for the change to take effect.</source>
        <translation>已在 .wslconfig 中将 WSL 网络模式设置为 mirrored。

需要重启 WSL(在终端运行 &quot;wsl --shutdown&quot;)才能生效。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="757"/>
        <source>

If the gateway is an older ws2tcp-router without token authentication, choose the Basic authentication method in Settings.</source>
        <translation>

如果网关是不支持 token 认证的旧版 ws2tcp-router,请在设置中选择 Basic 认证方式。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="813"/>
        <source>Token (recommended)</source>
        <translation>Token(推荐)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="814"/>
        <source>Basic (compatibility, being phased out)</source>
        <translation>Basic(仅为兼容,将被淘汰)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="822"/>
        <source>Token: log in once and open connections with a short-lived access token, so the password is not sent every time. Basic: send the password with every connection; only for a gateway (ws2tcp-router) that has no token authentication.</source>
        <translation>Token:登录一次,之后用短期有效的 access token 建立连接,不必每次都发送密码。Basic:每个连接都发送密码,仅用于没有 token 认证的网关(ws2tcp-router)。</translation>
    </message>
    <message>
        <source>http://host:port or socks5h://host:port (optional)</source>
        <translation>http://host:port 或 socks5h://host:port(可选)</translation>
    </message>
    <message>
        <source>Send all outgoing connections through this proxy server: to the gateway, direct requests, rule list downloads and update checks. Use http:// for an HTTP proxy, socks5h:// for a SOCKS5 proxy that resolves hostnames, or socks5:// to resolve them locally. Credentials can be given as user:password@host:port, with special characters percent-encoded.</source>
        <translation>所有出口连接都通过该代理服务器:访问网关、直连请求、规则列表下载和更新检查。http:// 表示 HTTP 代理,socks5h:// 表示由代理解析域名的 SOCKS5 代理,socks5:// 表示在本地解析域名。认证信息可写成 user:password@host:port,其中的特殊字符需要百分号编码。</translation>
    </message>
    <message>
        <source>Running</source>
        <translation>运行中</translation>
    </message>
    <message>
        <source>Use upstream proxy</source>
        <translation>使用上游代理</translation>
    </message>
    <message>
        <source>Upstream proxy</source>
        <translation>上游代理</translation>
    </message>
    <message>
        <source>Use HTTP/3 (QUIC)</source>
        <translation>使用 HTTP/3 (QUIC)</translation>
    </message>
    <message>
        <source>HTTP/3 mode changed to %1</source>
        <translation>HTTP/3 模式已切换为 %1</translation>
    </message>
    <message>
        <source>Failed to change the HTTP/3 mode: %1</source>
        <translation>切换 HTTP/3 模式失败:%1</translation>
    </message>
    <message>
        <source>Off (TCP only)</source>
        <translation>关闭 (仅 TCP)</translation>
    </message>
    <message>
        <source>On (fall back to TCP)</source>
        <translation>开启 (失败时回退 TCP)</translation>
    </message>
    <message>
        <source>Only (no TCP fallback)</source>
        <translation>仅 HTTP/3 (不回退 TCP)</translation>
    </message>
    <message>
        <source>Open gateway tunnels over HTTP/3 (QUIC, over UDP). On falls back to TCP when the network or the gateway does not allow it; Only makes connections fail instead. Only for wss:// gateways, and not used together with an upstream proxy.</source>
        <translation>通过 HTTP/3 (QUIC,基于 UDP) 建立到网关的隧道。“开启”在网络或网关不支持时回退到 TCP;“仅 HTTP/3”则直接让连接失败。仅适用于 wss:// 网关,设置了上游代理时不会使用。</translation>
    </message>
    <message>
        <source>HTTP/3 only cannot be used together with an upstream proxy, because QUIC cannot pass through one.</source>
        <translation>“仅使用 HTTP/3”不能与上游代理同时使用,因为 QUIC 无法通过代理。</translation>
    </message>
    <message>
        <source>The upstream proxy must be a URL such as http://host:port, socks5h://host:port or socks5://host:port.</source>
        <translation>上游代理必须是形如 http://host:port、socks5h://host:port 或 socks5://host:port 的 URL。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="826"/>
        <source>Authentication</source>
        <translation>认证方式</translation>
    </message>
    <message>
        <source>Check for updates on startup</source>
        <translation>启动时检查更新</translation>
    </message>
    <message>
        <source>Check for &amp;Updates...</source>
        <translation>检查更新(&amp;U)...</translation>
    </message>
    <message>
        <source>Failed to check for updates: %1</source>
        <translation>检查更新失败:%1</translation>
    </message>
    <message>
        <source>Check for Updates</source>
        <translation>检查更新</translation>
    </message>
    <message>
        <source>Update server returned an unexpected response.</source>
        <translation>更新服务器返回了意外的响应。</translation>
    </message>
    <message>
        <source>You are using the latest version (%1).</source>
        <translation>您正在使用最新版本(%1)。</translation>
    </message>
    <message>
        <source>Update Available</source>
        <translation>有可用更新</translation>
    </message>
    <message>
        <source>A new version %1 is available (you have %2).</source>
        <translation>有新版本 %1 可用(当前版本 %2)。</translation>
    </message>
    <message>
        <source>A new version %1 is available (you have %2). Update now?</source>
        <translation>有新版本 %1 可用(当前版本 %2)。是否立即更新?</translation>
    </message>
    <message>
        <source>Release Notes</source>
        <translation>发行说明</translation>
    </message>
    <message>
        <source>Close</source>
        <translation>关闭</translation>
    </message>
    <message>
        <source>Yes</source>
        <translation>是</translation>
    </message>
    <message>
        <source>No</source>
        <translation>否</translation>
    </message>
    <message>
        <source>Don&apos;t remind me again</source>
        <translation>不再提醒</translation>
    </message>
    <message>
        <source>To stop these startup checks, click &quot;Don&apos;t remind me again&quot;, or uncheck &quot;Check for updates on startup&quot; in Settings.</source>
        <translation>如需停止启动时的更新检查,请点击“不再提醒”,或在设置中取消勾选“启动时检查更新”。</translation>
    </message>
    <message>
        <source>Update checks at startup are turned off. To turn them back on, open Settings and check &quot;Check for updates on startup&quot;. You can still check manually from Help &gt; Check for Updates.</source>
        <translation>启动时的更新检查已关闭。如需重新开启,请打开设置并勾选“启动时检查更新”。您仍可通过“帮助 &gt; 检查更新”手动检查。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Restart now</source>
        <translation>立即重启</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Restart later</source>
        <translation>稍后重启</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: restart Windows later to finish setup.</source>
        <translation>安装 WSL:请稍后重启 Windows 以完成设置。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: restarting Windows...</source>
        <translation>安装 WSL:正在重启 Windows...</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: failed to restart Windows. Please restart it manually.</source>
        <translation>安装 WSL:重启 Windows 失败,请手动重启。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: another WSL command is already running.</source>
        <translation>安装 WSL:已有另一个 WSL 命令正在运行。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: already installed and ready.</source>
        <translation>安装 WSL:已安装,可以使用。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: Windows must be restarted first.</source>
        <translation>安装 WSL:请先重启 Windows。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: installing the WSL components...</source>
        <translation>安装 WSL:正在安装 WSL 组件...</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: components installed.</source>
        <translation>安装 WSL:组件已安装。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: the WSL components were not found after the install finished. Check the console window it opened for details.</source>
        <translation>安装 WSL:安装结束后未检测到 WSL 组件。请查看它打开的控制台窗口了解详情。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: done.</source>
        <translation>安装 WSL:完成。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: requesting administrator privileges...</source>
        <translation>安装 WSL:正在请求管理员权限...</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: cancelled (UAC prompt was declined).</source>
        <translation>安装 WSL:已取消(UAC 提示被拒绝)。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: failed to start elevated (Windows error %1).</source>
        <translation>安装 WSL:无法以管理员权限启动(Windows 错误 %1)。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: failed (exit code %1). Check the console window it opened for details.</source>
        <translation>安装 WSL:安装失败(退出码 %1)。请查看它打开的控制台窗口了解详情。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install Linux Distribution...</source>
        <translation>安装 Linux 发行版...</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install Linux Distribution</source>
        <translation>安装 Linux 发行版</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Choose the distribution to install:</source>
        <translation>选择要安装的发行版:</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: installing the %1 distribution...</source>
        <translation>安装 WSL:正在安装 %1 发行版...</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: the %1 distribution was not installed (exit code %2). Check the console window it opened for details.</source>
        <translation>安装 WSL:%1 发行版未能安装(退出码 %2)。请查看它打开的控制台窗口了解详情。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>WSL and the %1 distribution are installed and ready.</source>
        <translation>WSL 和 %1 发行版已安装,可以使用。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>The WSL components are installed. Use &quot;Install Linux Distribution&quot; in the WSL menu to install a distribution.</source>
        <translation>WSL 组件已安装。请使用 WSL 菜单中的&quot;安装 Linux 发行版&quot;来安装发行版。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>The WSL components have been installed.

Windows must be restarted before WSL can be used. After restarting, choose &quot;Install Linux Distribution&quot; in the WSL menu to install a distribution.

Restart now or later? If you restart now, save your work in other applications first.</source>
        <translation>已安装 WSL 组件。

需要重启 Windows 后才能使用 WSL。重启后请使用 WSL 菜单中的&quot;安装 Linux 发行版&quot;来安装发行版。

请选择立即重启还是稍后重启。如果立即重启,请先保存其他应用程序中的工作。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL Components</source>
        <translation>安装 WSL 组件</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: the WSL components are already installed.</source>
        <translation>安装 WSL:WSL 组件已安装。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install WSL: install the WSL components first (WSL menu).</source>
        <translation>安装 WSL:请先在 WSL 菜单中安装 WSL 组件。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>WSL is not installed or not ready. Use &quot;Install WSL Components&quot; and then &quot;Install Linux Distribution&quot; in the WSL menu first.</source>
        <translation>WSL 尚未安装或尚未就绪。请先依次使用 WSL 菜单中的&quot;安装 WSL 组件&quot;和&quot;安装 Linux 发行版&quot;。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>&amp;WSL</source>
        <translation>WSL(&amp;W)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install Node.js (via nvm) in WSL</source>
        <translation>在 WSL 中安装 Node.js(通过 nvm)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install opencode CLI in WSL</source>
        <translation>在 WSL 中安装 opencode CLI</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install Codex CLI in WSL</source>
        <translation>在 WSL 中安装 Codex CLI</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install Claude Code CLI in WSL</source>
        <translation>在 WSL 中安装 Claude Code CLI</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install Node.js (nvm)</source>
        <translation>安装 Node.js(nvm)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install opencode CLI</source>
        <translation>安装 opencode CLI</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install Codex CLI</source>
        <translation>安装 Codex CLI</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Install Claude Code CLI</source>
        <translation>安装 Claude Code CLI</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Show system proxy restart reminder</source>
        <translation>显示系统代理重启提醒</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Show WSL restart reminder</source>
        <translation>显示 WSL 重启提醒</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Prompt to enable WSL mirrored networking on startup</source>
        <translation>启动时提示启用 WSL 的 Mirrored 网络模式</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>A WSL operation is still running. Quitting now will interrupt it and may leave it partially installed.

Quit anyway?</source>
        <translation>WSL 操作仍在进行。现在退出会中断它,可能导致只安装了一部分。

仍要退出吗?</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>WSL is not using mirrored networking mode. Switch to mirrored mode now?

This updates .wslconfig; WSL will need a restart (&quot;wsl --shutdown&quot;) to apply it.</source>
        <translation>WSL 当前没有使用 mirrored 网络模式。现在切换为 mirrored 模式吗?

这会修改 .wslconfig;需要重启 WSL(运行 &quot;wsl --shutdown&quot;)才能生效。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>Don't ask again</source>
        <translation>不再提示</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>%1: another WSL command is already running.</source>
        <translation>%1:已有另一个 WSL 命令正在运行。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>%1: starting...</source>
        <translation>%1:正在启动...</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>%1: done.</source>
        <translation>%1:完成。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>%1: failed (exit code %2).</source>
        <translation>%1:失败(退出码 %2)。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>%1: failed to start (%2).</source>
        <translation>%1:无法启动(%2)。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1"/>
        <source>%1: bundled script %2 is missing or empty.</source>
        <translation>%1:内置脚本 %2 缺失或为空。</translation>
    </message>
    <message>
        <source>Edit...</source>
        <translation>编辑...</translation>
    </message>
    <message>
        <source>Edit, import or export the custom rules</source>
        <translation>编辑、导入或导出自定义规则</translation>
    </message>
    <message>
        <source>None</source>
        <translation>无</translation>
    </message>
    <message numerus="yes">
        <source>%n domain(s)</source>
        <translation><numerusform>%n 个域名</numerusform></translation>
    </message>
    <message numerus="yes">
        <source>%n line(s) ignored: not a domain</source>
        <translation><numerusform>%n 行已忽略:不是域名</numerusform></translation>
    </message>
    <message>
        <source>Import...</source>
        <translation>导入...</translation>
    </message>
    <message>
        <source>Export...</source>
        <translation>导出...</translation>
    </message>
    <message>
        <source>Import custom rules</source>
        <translation>导入自定义规则</translation>
    </message>
    <message>
        <source>Export custom rules</source>
        <translation>导出自定义规则</translation>
    </message>
    <message>
        <source>Text files (*.txt);;All files (*)</source>
        <translation>文本文件 (*.txt);;所有文件 (*)</translation>
    </message>
    <message>
        <source>Unable to read %1: %2</source>
        <translation>无法读取 %1:%2</translation>
    </message>
    <message>
        <source>Unable to write %1: %2</source>
        <translation>无法写入 %1:%2</translation>
    </message>
    <message>
        <source>%1 is too large to be a rules file.</source>
        <translation>%1 太大,不像是规则文件。</translation>
    </message>
    <message>
        <source>%1 contains no domains, so nothing was imported.</source>
        <translation>%1 中没有域名,未导入任何内容。</translation>
    </message>
    <message>
        <source>The file has %1 and the current rules have %2.

Merge keeps the current rules and adds the domains that are new. Replace discards the current rules.</source>
        <translation>文件中有 %1,当前规则中有 %2。

“合并”会保留当前规则并添加新的域名;“替换”会丢弃当前规则。</translation>
    </message>
    <message>
        <source>Merge</source>
        <translation>合并</translation>
    </message>
    <message>
        <source>Replace</source>
        <translation>替换</translation>
    </message>
    <message numerus="yes">
        <source>Added %n new domain(s).</source>
        <translation><numerusform>已添加 %n 个新域名。</numerusform></translation>
    </message>
    <message>
        <source>Unable to save the custom rules: %1</source>
        <translation>无法保存自定义规则:%1</translation>
    </message>
    <message>
        <source>Unable to create %1</source>
        <translation>无法创建 %1</translation>
    </message>
    <message>
        <source>Unable to import the custom rules from %1: %2</source>
        <translation>无法从 %1 导入自定义规则:%2</translation>
    </message>
    <message>
        <source>Domain learning</source>
        <translation>域名学习</translation>
    </message>
    <message>
        <source>In auto mode, record direct TCP results locally. Fallback may send unresolved names to the gateway. Rules are never changed automatically.</source>
        <translation>在 auto 模式下，本地记录 TCP 直连结果。回退时可能将未解析的域名发送给网关。不会自动修改规则。</translation>
    </message>
    <message>
        <source>Enable domain learning</source>
        <translation>启用域名学习</translation>
    </message>
    <message>
        <source>Retry failed connections through the gateway</source>
        <translation>直连失败时通过网关重试</translation>
    </message>
    <message>
        <source>Direct timeout (seconds)</source>
        <translation>直连超时（秒）</translation>
    </message>
    <message>
        <source>Minimum failures</source>
        <translation>最少失败次数</translation>
    </message>
    <message>
        <source>Minimum gateway success (%)</source>
        <translation>最低网关成功率（%）</translation>
    </message>
    <message>
        <source>Retention (days)</source>
        <translation>保留天数</translation>
    </message>
    <message>
        <source>Observation window (hours)</source>
        <translation>观察窗口（小时）</translation>
    </message>
    <message>
        <source>Data file</source>
        <translation>数据文件</translation>
    </message>
    <message>
        <source>Stop the proxy before changing these settings.</source>
        <translation>请先停止代理再修改设置。</translation>
    </message>
    <message>
        <source>Domain:port</source>
        <translation>域名:端口</translation>
    </message>
    <message>
        <source>Direct OK</source>
        <translation>直连成功</translation>
    </message>
    <message>
        <source>Direct failed</source>
        <translation>直连失败</translation>
    </message>
    <message>
        <source>Gateway OK</source>
        <translation>网关成功</translation>
    </message>
    <message>
        <source>Gateway failed</source>
        <translation>网关失败</translation>
    </message>
    <message>
        <source>Rate</source>
        <translation>成功率</translation>
    </message>
    <message>
        <source>Candidate</source>
        <translation>候选</translation>
    </message>
    <message>
        <source>Last error</source>
        <translation>最近错误</translation>
    </message>
    <message>
        <source>Refresh</source>
        <translation>刷新</translation>
    </message>
    <message>
        <source>Export candidates...</source>
        <translation>导出候选域名...</translation>
    </message>
    <message>
        <source>Clear history</source>
        <translation>清空记录</translation>
    </message>
    <message>
        <source>Observations</source>
        <translation>观察记录</translation>
    </message>
    <message>
        <source>Last %1 h   ·   Direct %2 OK / %3 failed   ·   Gateway %4 OK / %5 failed   ·   %6 candidates</source>
        <translation>最近 %1 小时   ·   直连成功 %2 / 失败 %3   ·   网关成功 %4 / 失败 %5   ·   候选域名 %6 个</translation>
    </message>
    <message>
        <source>Delete all recorded observations? Custom rules will be kept.</source>
        <translation>删除全部观察记录？自定义规则将保留。</translation>
    </message>
    <message>
        <source>Export candidates</source>
        <translation>导出候选域名</translation>
    </message>
    <message>
        <source>Choose a separate export file.</source>
        <translation>请选择其他文件用于导出。</translation>
    </message>
    <message>
        <source>Enable learning and start the proxy to view observations.</source>
        <translation>启用学习并启动代理后即可查看观察记录。</translation>
    </message>
    <message>
        <source>Domain learning...</source>
        <translation>域名学习...</translation>
    </message>
    <message>
        <source>Connection timeout (seconds)</source>
        <translation>连接超时（秒）</translation>
    </message>
    <message>
        <source>TUN Fake-IP family</source>
        <translation>TUN Fake-IP 地址族</translation>
    </message>
</context>
<context>
    <name>QObject</name>
    <message>
        <location filename="../src/main.cpp" line="116"/>
        <location filename="../src/main.cpp" line="125"/>
        <location filename="../src/main.cpp" line="149"/>
        <source>ws2tcp-local</source>
        <translation>ws2tcp-local</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="117"/>
        <source>Unable to restore the system proxy: %1</source>
        <translation>无法恢复系统代理:%1</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="126"/>
        <source>Unable to clear user settings</source>
        <translation>无法清除用户设置</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="150"/>
        <source>Unable to create the single-instance service: %1</source>
        <translation>无法创建单实例服务:%1</translation>
    </message>
</context>
</TS>
