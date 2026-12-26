//! Demand-start Wintun broker. No proxy configuration or credentials enter this process.
use anyhow::{Context, Result, bail, ensure};
use std::{
    env,
    ffi::{OsStr, OsString},
    io,
    os::windows::ffi::OsStringExt,
    path::PathBuf,
    ptr,
    time::{Duration, Instant},
};
use tokio::{
    net::windows::named_pipe::{NamedPipeServer, ServerOptions},
    sync::oneshot,
};
use windows_service::{
    define_windows_service,
    service::{
        ServiceAccess, ServiceControl, ServiceControlAccept, ServiceErrorControl, ServiceExitCode,
        ServiceInfo, ServiceStartType, ServiceState, ServiceStatus, ServiceType,
    },
    service_control_handler::{self, ServiceControlHandlerResult},
    service_dispatcher,
    service_manager::{ServiceManager, ServiceManagerAccess},
};
use windows_sys::Win32::{
    Foundation::LocalFree,
    Security::{
        Authorization::ConvertStringSecurityDescriptorToSecurityDescriptorW,
        DACL_SECURITY_INFORMATION, PSECURITY_DESCRIPTOR, SECURITY_ATTRIBUTES,
    },
    System::{Com::CoTaskMemFree, Services::SetServiceObjectSecurity},
    UI::Shell::{FOLDERID_ProgramFiles, SHGetKnownFolderPath},
};
use ws2tcp_local_core::broker::{NAME, PIPE, serve_client};

struct Descriptor(PSECURITY_DESCRIPTOR);
impl Descriptor {
    fn new(sddl: &str) -> Result<Self> {
        let wide: Vec<_> = sddl.encode_utf16().chain([0]).collect();
        let mut sd = ptr::null_mut();
        // SAFETY: the input is NUL terminated and Windows allocates the returned descriptor.
        if unsafe {
            ConvertStringSecurityDescriptorToSecurityDescriptorW(
                wide.as_ptr(),
                1,
                &mut sd,
                ptr::null_mut(),
            )
        } == 0
        {
            return Err(io::Error::last_os_error().into());
        }
        Ok(Self(sd))
    }
}
impl Drop for Descriptor {
    fn drop(&mut self) {
        // SAFETY: the descriptor is uniquely owned and allocated by the conversion API.
        unsafe {
            LocalFree(self.0);
        }
    }
}

// Never register a LocalSystem binary in a user's Downloads directory or
// follow a junction out of the administrator-controlled installation tree.
fn installed_exe() -> Result<PathBuf> {
    let mut path = ptr::null_mut();
    // SAFETY: SHGetKnownFolderPath returns a NUL-terminated COM allocation on success.
    let mut root = unsafe {
        ensure!(
            SHGetKnownFolderPath(&FOLDERID_ProgramFiles, 0, ptr::null_mut(), &mut path) == 0,
            "cannot locate Program Files"
        );
        let mut len = 0;
        while *path.add(len) != 0 {
            len += 1;
        }
        let value = OsString::from_wide(std::slice::from_raw_parts(path, len));
        CoTaskMemFree(path.cast());
        PathBuf::from(value)
    };
    use std::os::windows::fs::MetadataExt;
    for part in ["ws2tcp-local", "bin", "ws2tcp-local-service.exe"] {
        root.push(part);
        ensure!(
            root.symlink_metadata()?.file_attributes() & 0x400 == 0,
            "unexpected reparse point"
        );
    }
    ensure!(
        env::current_exe()?.canonicalize()? == root.canonicalize()?,
        "install under Program Files\\ws2tcp-local\\bin first"
    );
    Ok(root)
}

fn validate_sid(sid: &str) -> Result<()> {
    ensure!(
        sid.len() <= 128
            && (sid.starts_with("S-1-5-21-") || sid.starts_with("S-1-12-1-"))
            && sid
                .split('-')
                .skip(1)
                .all(|n| !n.is_empty() && n.bytes().all(|b| b.is_ascii_digit())),
        "expected a Windows user SID"
    );
    Ok(())
}

fn install(sid: &str) -> Result<()> {
    validate_sid(sid)?;
    let exe = installed_exe()?;
    ensure!(
        exe.with_file_name("wintun.dll").is_file(),
        "missing wintun.dll"
    );
    // Only local admins/System can change or delete the service. The installing
    // account may query status (LC) and start (RP), without modifying ImagePath.
    let acl = Descriptor::new(&format!("D:P(A;;GA;;;SY)(A;;GA;;;BA)(A;;LCRP;;;{sid})"))?;
    let scm = ServiceManager::local_computer(None::<&str>, ServiceManagerAccess::CREATE_SERVICE)?;
    let svc = scm.create_service(
        &ServiceInfo {
            name: NAME.into(),
            display_name: "ws2tcp-local TUN".into(),
            service_type: ServiceType::OWN_PROCESS,
            start_type: ServiceStartType::OnDemand,
            error_control: ServiceErrorControl::Normal,
            executable_path: exe,
            launch_arguments: vec!["--run".into(), sid.into()],
            dependencies: vec![],
            account_name: None,
            account_password: None,
        },
        ServiceAccess::WRITE_DAC | ServiceAccess::DELETE,
    )?;
    // SAFETY: both handles remain live for the duration of the call.
    if unsafe { SetServiceObjectSecurity(svc.raw_handle(), DACL_SECURITY_INFORMATION, acl.0) } == 0
    {
        let err = io::Error::last_os_error();
        svc.delete()?;
        return Err(err.into());
    }
    Ok(())
}

fn uninstall() -> Result<()> {
    let scm = ServiceManager::local_computer(None::<&str>, ServiceManagerAccess::CONNECT)?;
    let svc = match scm.open_service(
        NAME,
        ServiceAccess::QUERY_STATUS | ServiceAccess::STOP | ServiceAccess::DELETE,
    ) {
        Ok(svc) => svc,
        Err(windows_service::Error::Winapi(e)) if e.raw_os_error() == Some(1060) => return Ok(()),
        Err(e) => return Err(e.into()),
    };
    let deadline = Instant::now() + Duration::from_secs(20);
    loop {
        match svc.query_status()?.current_state {
            ServiceState::Stopped => break,
            ServiceState::Running => {
                svc.stop()?;
            }
            _ => {}
        }
        ensure!(Instant::now() < deadline, "service did not stop");
        std::thread::sleep(Duration::from_millis(150));
    }
    svc.delete()?;
    Ok(())
}

fn create_pipe(sid: &str) -> Result<NamedPipeServer> {
    let sd = Descriptor::new(&format!("D:P(A;;GA;;;SY)(A;;GRGW;;;{sid})"))?;
    let mut attrs = SECURITY_ATTRIBUTES {
        nLength: std::mem::size_of::<SECURITY_ATTRIBUTES>() as _,
        lpSecurityDescriptor: sd.0,
        bInheritHandle: 0,
    };
    // SAFETY: CreateNamedPipe copies these security attributes before returning.
    Ok(unsafe {
        ServerOptions::new()
            .first_pipe_instance(true)
            .max_instances(1)
            .reject_remote_clients(true)
            .create_with_security_attributes_raw(PIPE, ptr::from_mut(&mut attrs).cast())?
    })
}

define_windows_service!(entry, service_main);
fn service_main(_: Vec<OsString>) {
    let _ = run_service();
}

fn run_service() -> Result<()> {
    let (tx, rx) = oneshot::channel();
    let mut stop = Some(tx);
    let handle = service_control_handler::register(NAME, move |control| {
        match control {
            ServiceControl::Stop | ServiceControl::Shutdown => {
                if let Some(tx) = stop.take() {
                    let _ = tx.send(());
                }
            }
            ServiceControl::Interrogate => (),
            _ => return ServiceControlHandlerResult::NotImplemented,
        }
        ServiceControlHandlerResult::NoError
    })?;
    let report = |state, exit_code| {
        handle.set_service_status(ServiceStatus {
            service_type: ServiceType::OWN_PROCESS,
            current_state: state,
            controls_accepted: if state == ServiceState::Running {
                ServiceControlAccept::STOP | ServiceControlAccept::SHUTDOWN
            } else {
                ServiceControlAccept::empty()
            },
            exit_code: ServiceExitCode::Win32(exit_code),
            checkpoint: 0,
            wait_hint: Duration::ZERO,
            process_id: None,
        })
    };
    let result = (|| -> Result<()> {
        // SCM start arguments come from unprivileged clients. Use only the
        // registered ImagePath arguments for the identity allowed on the pipe.
        let sid = env::args().nth(2).context("missing user SID")?;
        validate_sid(&sid)?;
        let runtime = tokio::runtime::Builder::new_current_thread()
            .enable_all()
            .build()?;
        runtime.block_on(async {
            let pipe = create_pipe(&sid)?;
            report(ServiceState::Running, 0)?;
            let session = async {
                tokio::time::timeout(Duration::from_secs(20), pipe.connect()).await??;
                serve_client(pipe).await
            };
            tokio::select! {_ = rx=>Ok(()), result=session=>result}
        })
    })();
    let disconnected = result
        .as_ref()
        .err()
        .and_then(|e| e.downcast_ref::<io::Error>())
        .is_some_and(|e| {
            matches!(
                e.kind(),
                io::ErrorKind::UnexpectedEof
                    | io::ErrorKind::BrokenPipe
                    | io::ErrorKind::ConnectionReset
            )
        });
    report(
        ServiceState::Stopped,
        if result.is_ok() || disconnected { 0 } else { 1 },
    )?;
    result
}

fn main() -> Result<()> {
    let args: Vec<_> = env::args_os().skip(1).collect();
    match args.as_slice() {
        [flag, sid] if flag == OsStr::new("--install") => {
            install(sid.to_str().context("invalid SID")?)
        }
        [flag, _] if flag == OsStr::new("--run") => Ok(service_dispatcher::start(NAME, entry)?),
        [flag] if flag == OsStr::new("--uninstall") => uninstall(),
        _ => bail!("expected --install <user SID> or --uninstall"),
    }
}
