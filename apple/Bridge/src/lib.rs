//! One session per provider start. Swift retains the handle until the worker
//! returns and serializes packet submission with stop on its lifecycle queue.
use anyhow::{Context, Result, ensure};
use std::{
    ffi::{CStr, c_char, c_void},
    net::{IpAddr, SocketAddr},
    slice,
};
use tokio::sync::{mpsc, watch};
use ws2tcp_local_core::{
    ProxyMode, Settings, SettingsOverrides, run_packet_flow, service::run_with_ingress,
};

pub struct Session {
    input: mpsc::Sender<Vec<u8>>,
    stop: watch::Sender<bool>,
    // Only the worker takes the receiver. The caller can cancel even before run starts.
    receiver: std::sync::Mutex<Option<mpsc::Receiver<Vec<u8>>>>,
}

#[unsafe(no_mangle)]
pub extern "C" fn ws_packet_new() -> *mut Session {
    let (input, receiver) = mpsc::channel(128);
    Box::into_raw(Box::new(Session {
        input,
        stop: watch::channel(false).0,
        receiver: std::sync::Mutex::new(Some(receiver)),
    }))
}

/// # Safety
/// The handle must be live and bytes readable for len bytes for this call.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn ws_packet_push(s: &Session, bytes: *const u8, len: usize) {
    if !bytes.is_null() && (1..=65535).contains(&len) {
        // Drop on congestion instead of blocking a Network Extension callback.
        let _ = s
            .input
            .try_send(unsafe { slice::from_raw_parts(bytes, len) }.to_vec());
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn ws_packet_stop(s: &Session) {
    s.stop.send_replace(true);
}

/// # Safety
/// Called once after the worker and all packet submissions have finished.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn ws_packet_free(s: *mut Session) {
    drop(unsafe { Box::from_raw(s) });
}

type Ready = extern "C" fn(*mut c_void);
type Write = extern "C" fn(*mut c_void, *const u8, usize) -> bool;

/// # Safety
/// All pointers must stay valid throughout this blocking call. The callbacks
/// run synchronously on this thread and must copy packet bytes before returning.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn ws_packet_run(
    s: &Session,
    gateway: *const c_char,
    credentials: *const c_char,
    global: bool,
    dns: *const u8,
    family: u8,
    scope: u32,
    context: *mut c_void,
    ready: Ready,
    write: Write,
) -> bool {
    let run = || -> Result<()> {
        let gateway = unsafe { CStr::from_ptr(gateway) }.to_str()?;
        let credentials = unsafe { CStr::from_ptr(credentials) }.to_str()?;
        ensure!(gateway.starts_with("wss://"), "secure gateway required");
        let ip = match family {
            4 => IpAddr::from(unsafe { *dns.cast::<[u8; 4]>() }),
            6 => IpAddr::from(unsafe { *dns.cast::<[u8; 16]>() }),
            _ => anyhow::bail!("no usable system resolver"),
        };
        let mut upstream = SocketAddr::new(ip, 53);
        if let SocketAddr::V6(v6) = &mut upstream {
            v6.set_scope_id(scope);
        }
        let settings = Settings::resolve(SettingsOverrides {
            gateway: Some(gateway.into()),
            basic_auth: (!credentials.is_empty()).then(|| credentials.into()),
            proxy_mode: Some(if global {
                ProxyMode::Global
            } else {
                ProxyMode::Auto
            }),
            ..Default::default()
        })?;
        let packets = s
            .receiver
            .lock()
            .unwrap()
            .take()
            .context("already running")?;
        let mut stop = s.stop.subscribe();
        let runtime = tokio::runtime::Builder::new_current_thread()
            .enable_all()
            .build()?;
        let result = runtime.block_on(async {
            let service = run_with_ingress(
                settings,
                std::future::pending(),
                mpsc::unbounded_channel().1,
                mpsc::unbounded_channel().1,
                false,
                |gateway| {
                    run_packet_flow(
                        gateway,
                        upstream,
                        packets,
                        |data| write(context, data.as_ptr(), data.len()),
                        || ready(context),
                    )
                },
            );
            tokio::select! {
                biased;
                _ = stop.wait_for(|stopped| *stopped) => Ok(()),
                result = service => result,
            }
        });
        runtime.shutdown_background();
        result
    };
    run().is_ok()
}
