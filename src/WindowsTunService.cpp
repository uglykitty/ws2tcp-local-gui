#include "WindowsTunService.h"

#include <QCoreApplication>
#include <QDir>
#include <QMessageBox>
#include <QPushButton>
#include <windows.h>
#include <sddl.h>
#include <shlobj.h>

namespace WindowsTunService {
static QString tr(const char *text) { return QCoreApplication::translate("MainWindow", text); }

State state() {
  auto manager = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
  if (!manager) return State::Unavailable;
  auto service = OpenServiceW(manager, L"ws2tcp-local-tun", SERVICE_QUERY_STATUS);
  const auto error = GetLastError();
  CloseServiceHandle(manager);
  if (!service)
    return error == ERROR_SERVICE_DOES_NOT_EXIST ? State::Missing : State::Unavailable;
  SERVICE_STATUS status{};
  const bool ok = QueryServiceStatus(service, &status);
  CloseServiceHandle(service);
  if (!ok) return State::Unavailable;
  return status.dwCurrentState == SERVICE_STOPPED ? State::Stopped : State::Active;
}

static QString userSid() {
  HANDLE token;
  if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return {};
  alignas(TOKEN_USER) BYTE data[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE];
  DWORD size;
  const bool ok = GetTokenInformation(token, TokenUser, data, sizeof(data), &size);
  CloseHandle(token);
  LPWSTR sid;
  if (!ok || !ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER *>(data)->User.Sid, &sid))
    return {};
  const auto result = QString::fromWCharArray(sid);
  LocalFree(sid);
  return result;
}

bool configure(QWidget *parent, bool install, bool start) {
  const auto title = tr("Windows TUN service");
  QMessageBox box(QMessageBox::Question, title,
      install ? tr("Allow this Windows account to route system traffic through TUN? Installation requires administrator approval. The service exits when TUN disconnects.")
              : tr("Remove the TUN service for this computer?"),
      QMessageBox::Cancel, parent);
  auto *confirm = box.addButton(start ? tr("Install and start") :
      (install ? tr("Install") : tr("Uninstall")), QMessageBox::AcceptRole);
  box.exec();
  if (box.clickedButton() != confirm) return false;

  PWSTR root = nullptr;
  if (FAILED(SHGetKnownFolderPath(FOLDERID_ProgramFiles, 0, nullptr, &root))) return false;
  QDir dir(QString::fromWCharArray(root) + "/ws2tcp-local/bin");
  CoTaskMemFree(root);
  const auto sid = userSid();
  if (sid.isEmpty() || !dir.exists("ws2tcp-local-service.exe") ||
      (install && !dir.exists("wintun.dll"))) {
    QMessageBox::warning(parent, title, tr("Install the application and Wintun in the default Program Files location first."));
    return false;
  }
  const auto path = QDir::toNativeSeparators(dir.filePath("ws2tcp-local-service.exe")).toStdWString();
  const auto args = (install ? QString("--install ") + sid : QString("--uninstall")).toStdWString();
  SHELLEXECUTEINFOW info{};
  info.cbSize = sizeof(info);
  info.hwnd = reinterpret_cast<HWND>(parent->winId());
  info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
  info.lpVerb = L"runas";
  info.lpFile = path.c_str();
  info.lpParameters = args.c_str();
  info.nShow = SW_HIDE;
  if (ShellExecuteExW(&info)) {
    DWORD code;
    const bool ok = WaitForSingleObject(info.hProcess, 30000) == WAIT_OBJECT_0 &&
                    GetExitCodeProcess(info.hProcess, &code) && code == 0;
    CloseHandle(info.hProcess);
    if (ok) return true;
  } else if (GetLastError() == ERROR_CANCELLED) {
    return false;
  }
  QMessageBox::warning(parent, title, tr("Could not update the Windows TUN service."));
  return false;
}
}
