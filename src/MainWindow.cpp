#include "MainWindow.h"

#include "CustomRules.h"
#include "UpdateDownloadDialog.h"
#include "UpstreamProxy.h"

#include <QByteArray>
#include <QActionGroup>
#include <QApplication>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMenuBar>
#include <QMessageBox>
#include <QMetaObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QScrollBar>
#include <QStandardPaths>
#include <QStyle>
#include <QStatusBar>
#include <QSysInfo>
#include <QTimer>
#include <QToolBar>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#ifdef Q_OS_WIN
#include <QProcess>

#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include "WindowsTunService.h"
#include <shlobj.h>
#endif

#include <cmath>
#include <string>
#include <utility>

#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
#include "SystemProxy.h"
#endif
#ifdef Q_OS_WIN
#include "WslConfig.h"
#include "WslDistributions.h"
#endif

namespace {

constexpr auto kDefaultListenAddress = "127.0.0.1:3128";
constexpr auto kUpdateManifestUrl =
    "https://wangguofang.net/ws2tcp-local/releases/latest.json";
constexpr int kStartupUpdateCheckDelayMs = 3000;

bool isVersionNewer(const QString &remote, const QString &local) {
  const QStringList remoteParts = remote.split(QLatin1Char('.'));
  const QStringList localParts = local.split(QLatin1Char('.'));
  const int partCount = std::max(remoteParts.size(), localParts.size());
  for (int i = 0; i < partCount; ++i) {
    const int remoteValue =
        i < remoteParts.size() ? remoteParts.at(i).toInt() : 0;
    const int localValue =
        i < localParts.size() ? localParts.at(i).toInt() : 0;
    if (remoteValue != localValue) {
      return remoteValue > localValue;
    }
  }
  return false;
}

QIcon applicationIcon() {
  QIcon icon(":/icons/app-icon.png");
  if (icon.isNull()) {
    icon = QApplication::style()->standardIcon(QStyle::SP_ComputerIcon);
  }
  return icon;
}

enum TrayState { kTrayStopped = 0, kTrayRunning = 1, kTrayError = 2 };

// The application icon with a status dot in its bottom right corner. The dot
// has a light ring inside a dark one, so that it shows on light and dark
// panels alike.
QIcon statusBadgeIcon(const QIcon &base, const QColor &color) {
  QIcon icon;
  for (const int size : {16, 22, 24, 32, 48, 64, 128}) {
    QPixmap pixmap = base.pixmap(size, size);
    if (pixmap.isNull()) {
      continue;
    }
    pixmap = pixmap.scaled(size, size, Qt::KeepAspectRatio,
                           Qt::SmoothTransformation);

    const double radius = size * 0.22;
    const QPointF center(pixmap.width() - radius - size * 0.06,
                         pixmap.height() - radius - size * 0.06);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 110));
    painter.drawEllipse(center, radius + size * 0.07, radius + size * 0.07);
    painter.setBrush(Qt::white);
    painter.drawEllipse(center, radius + size * 0.04, radius + size * 0.04);
    painter.setBrush(color);
    painter.drawEllipse(center, radius, radius);
    painter.end();
    icon.addPixmap(pixmap);
  }
  return icon.isNull() ? base : icon;
}

QPixmap gearPixmap(int size, const QColor &color) {
  QPixmap pixmap(size, size);
  pixmap.fill(Qt::transparent);

  constexpr int toothCount = 8;
  constexpr double pi = 3.14159265358979323846;
  const QPointF center(size / 2.0, size / 2.0);
  const double outerRadius = size * 0.46;
  const double rootRadius = size * 0.34;

  QPainterPath gear;
  for (int point = 0; point < toothCount * 4; ++point) {
    const double radius = point % 4 < 2 ? outerRadius : rootRadius;
    const double angle = -pi / 2.0 + point * pi / (toothCount * 2.0);
    const QPointF vertex(center.x() + std::cos(angle) * radius,
                         center.y() + std::sin(angle) * radius);
    if (point == 0) {
      gear.moveTo(vertex);
    } else {
      gear.lineTo(vertex);
    }
  }
  gear.closeSubpath();
  gear.addEllipse(center, size * 0.14, size * 0.14);
  gear.setFillRule(Qt::OddEvenFill);

  QPainter painter(&pixmap);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.fillPath(gear, color);
  return pixmap;
}

QIcon settingsIcon(const QPalette &palette) {
  QIcon icon;
  for (const int size : {16, 24, 32}) {
    icon.addPixmap(gearPixmap(size, palette.color(QPalette::ButtonText)),
                   QIcon::Normal);
    icon.addPixmap(gearPixmap(size, palette.color(QPalette::Disabled,
                                                  QPalette::ButtonText)),
                   QIcon::Disabled);
  }
  return icon;
}

// The rest of the menu/toolbar icon set follows the same hand-drawn,
// palette-tinted approach as gearPixmap/settingsIcon above so every icon
// automatically matches the active theme (including dark mode) and renders
// crisply at any DPI, instead of shipping raster assets.
using IconPathBuilder = std::function<void(QPainterPath &, int)>;

QPixmap fillPathPixmap(int size, const QColor &color,
                       const IconPathBuilder &build) {
  QPixmap pixmap(size, size);
  pixmap.fill(Qt::transparent);
  QPainterPath path;
  build(path, size);
  QPainter painter(&pixmap);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.fillPath(path, color);
  return pixmap;
}

QIcon fillPathIcon(const QPalette &palette, const IconPathBuilder &build) {
  QIcon icon;
  for (const int size : {16, 24, 32}) {
    icon.addPixmap(fillPathPixmap(size, palette.color(QPalette::ButtonText),
                                  build),
                   QIcon::Normal);
    icon.addPixmap(fillPathPixmap(size,
                                  palette.color(QPalette::Disabled,
                                                QPalette::ButtonText),
                                  build),
                   QIcon::Disabled);
  }
  return icon;
}

QPixmap strokePathPixmap(int size, const QColor &color,
                         const IconPathBuilder &build) {
  QPixmap pixmap(size, size);
  pixmap.fill(Qt::transparent);
  QPainterPath path;
  build(path, size);
  QPainter painter(&pixmap);
  painter.setRenderHint(QPainter::Antialiasing);
  QPen pen(color, std::max(1.0, size * 0.09));
  pen.setCapStyle(Qt::RoundCap);
  pen.setJoinStyle(Qt::RoundJoin);
  painter.setPen(pen);
  painter.setBrush(Qt::NoBrush);
  painter.drawPath(path);
  return pixmap;
}

QIcon strokePathIcon(const QPalette &palette, const IconPathBuilder &build) {
  QIcon icon;
  for (const int size : {16, 24, 32}) {
    icon.addPixmap(strokePathPixmap(size, palette.color(QPalette::ButtonText),
                                    build),
                   QIcon::Normal);
    icon.addPixmap(strokePathPixmap(size,
                                    palette.color(QPalette::Disabled,
                                                  QPalette::ButtonText),
                                    build),
                   QIcon::Disabled);
  }
  return icon;
}

QPixmap glyphPixmap(int size, const QColor &color, QChar glyph) {
  QPixmap pixmap(size, size);
  pixmap.fill(Qt::transparent);
  QPainter painter(&pixmap);
  painter.setRenderHint(QPainter::Antialiasing);
  const qreal margin = size * 0.12;
  QPen pen(color, std::max(1.0, size * 0.08));
  painter.setPen(pen);
  painter.setBrush(Qt::NoBrush);
  painter.drawEllipse(QRectF(margin, margin, size - 2 * margin,
                             size - 2 * margin));
  QFont font = painter.font();
  font.setBold(true);
  font.setPixelSize(static_cast<int>(size * 0.5));
  painter.setFont(font);
  painter.setPen(color);
  painter.drawText(pixmap.rect(), Qt::AlignCenter, glyph);
  return pixmap;
}

QIcon glyphIcon(const QPalette &palette, QChar glyph) {
  QIcon icon;
  for (const int size : {16, 24, 32}) {
    icon.addPixmap(glyphPixmap(size, palette.color(QPalette::ButtonText),
                               glyph),
                   QIcon::Normal);
    icon.addPixmap(glyphPixmap(size,
                               palette.color(QPalette::Disabled,
                                             QPalette::ButtonText),
                               glyph),
                   QIcon::Disabled);
  }
  return icon;
}

void playPath(QPainterPath &path, int size) {
  path.moveTo(size * 0.32, size * 0.20);
  path.lineTo(size * 0.32, size * 0.80);
  path.lineTo(size * 0.80, size * 0.50);
  path.closeSubpath();
}

void stopPath(QPainterPath &path, int size) {
  const qreal margin = size * 0.26;
  path.addRoundedRect(margin, margin, size - 2 * margin, size - 2 * margin,
                      size * 0.08, size * 0.08);
}

void exitPath(QPainterPath &path, int size) {
  const QRectF circle(size * 0.22, size * 0.24, size * 0.56, size * 0.56);
  path.arcMoveTo(circle, 125);
  path.arcTo(circle, 125, 290);
  path.moveTo(size * 0.5, size * 0.12);
  path.lineTo(size * 0.5, size * 0.42);
}

void terminalPath(QPainterPath &path, int size) {
  const QRectF frame(size * 0.14, size * 0.22, size * 0.72, size * 0.56);
  path.addRoundedRect(frame, size * 0.06, size * 0.06);
  const qreal chevronX = frame.left() + size * 0.14;
  path.moveTo(chevronX, frame.top() + size * 0.14);
  path.lineTo(chevronX + size * 0.12, frame.center().y());
  path.lineTo(chevronX, frame.bottom() - size * 0.14);
  path.moveTo(chevronX + size * 0.16, frame.bottom() - size * 0.14);
  path.lineTo(chevronX + size * 0.34, frame.bottom() - size * 0.14);
}

void downloadPath(QPainterPath &path, int size) {
  const qreal cx = size * 0.5;
  path.moveTo(cx, size * 0.14);
  path.lineTo(cx, size * 0.54);
  path.moveTo(cx - size * 0.16, size * 0.40);
  path.lineTo(cx, size * 0.58);
  path.lineTo(cx + size * 0.16, size * 0.40);
  path.moveTo(size * 0.20, size * 0.70);
  path.lineTo(size * 0.20, size * 0.84);
  path.lineTo(size * 0.80, size * 0.84);
  path.lineTo(size * 0.80, size * 0.70);
}

void wifiPath(QPainterPath &path, int size) {
  const QPointF base(size * 0.5, size * 0.76);
  path.addEllipse(base, size * 0.045, size * 0.045);
  for (const double radius : {0.18, 0.32, 0.46}) {
    const QRectF rect(base.x() - size * radius, base.y() - size * radius,
                      size * radius * 2, size * radius * 2);
    path.arcMoveTo(rect, 35);
    path.arcTo(rect, 35, 110);
  }
}

void refreshPath(QPainterPath &path, int size) {
  const QRectF circle(size * 0.2, size * 0.2, size * 0.6, size * 0.6);
  path.arcMoveTo(circle, 40);
  path.arcTo(circle, 40, 260);

  constexpr double pi = 3.14159265358979323846;
  const double angle = 40.0 * pi / 180.0;
  const QPointF center = circle.center();
  const double radius = circle.width() / 2.0;
  const QPointF tip(center.x() + radius * std::cos(angle),
                    center.y() - radius * std::sin(angle));
  const double tangent = angle + pi / 2.0;
  const QPointF direction(std::cos(tangent), -std::sin(tangent));
  const QPointF normal(-direction.y(), direction.x());
  const double headLength = size * 0.16;
  const double headWidth = size * 0.12;
  const QPointF back = tip - direction * headLength;
  path.moveTo(tip);
  path.lineTo(back + normal * headWidth);
  path.moveTo(tip);
  path.lineTo(back - normal * headWidth);
}

#ifdef Q_OS_WIN
// wsl.exe mis-reconstructs the Linux command line when an argv element it
// receives contains embedded double quotes (verified empirically: even
// `bash -lc "echo \"A $HOME\""` loses the $HOME expansion) -- so install
// logic lives in real .sh files under src/resources/wsl, bundled as Qt
// resources, and gets shipped into WSL as a script file instead of an
// inline -c string. See MainWindow::runWslScript.
QByteArray readBundledScript(const QString &resourcePath) {
  QFile file(resourcePath);
  if (!file.open(QIODevice::ReadOnly)) {
    return QByteArray();
  }
  // On a Windows checkout these .sh resources can end up with CRLF line
  // endings (core.autocrlf). That stray '\r' rides along into WSL's bash,
  // e.g. turning "set -eo pipefail" into "set -eo pipefail\r" -- bash then
  // rejects "pipefail\r" as an invalid option name. Normalize to LF since
  // this only ever runs as a Unix shell script.
  QByteArray script = file.readAll();
  script.replace("\r\n", "\n");
  return script;
}

// wsl.exe's own launcher messages (install progress, "not installed" /
// "run wsl --update" style diagnostics, ...) come out as UTF-16LE with no
// BOM whenever stdout isn't a real console, which ours never is -- while
// actual output relayed from inside the distro (curl, npm, nvm, ...) is
// plain UTF-8. Detect the former by its telltale alternating-NUL bytes.
QString decodeWslOutput(const QByteArray &data) {
  const bool looksUtf16Le =
      data.size() >= 4 && data.at(1) == '\0' && data.at(3) == '\0';
  if (looksUtf16Le) {
    return QString::fromUtf16(
        reinterpret_cast<const char16_t *>(data.constData()),
        data.size() / 2);
  }
  return QString::fromUtf8(data);
}
#endif

// A gfwlist source the core accepts: an http:// or https:// URL with a host.
bool isGfwlistUrl(const QString &text) {
  const QUrl url(text, QUrl::StrictMode);
  return url.isValid() && !url.host().isEmpty() &&
         (url.scheme() == "http" || url.scheme() == "https");
}

// The non-blank lines of text, trimmed.
QStringList nonBlankLines(const QString &text) {
  QStringList lines;
  for (const QString &line : text.split('\n')) {
    const QString trimmed = line.trimmed();
    if (!trimmed.isEmpty()) {
      lines << trimmed;
    }
  }
  return lines;
}

}  // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
  SystemProxy::recoverStaleSettings();
#endif
  handle_ = ws2tcp_handle_new();

  auto *central = new QWidget(this);
  auto *root = new QVBoxLayout(central);
  auto *form = new QFormLayout();
  form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

  listenEdit_ = new QLineEdit(kDefaultListenAddress, this);
  socksListenEdit_ = new QLineEdit(this);
  socksListenEdit_->setPlaceholderText(
      tr("127.0.0.1:1080 (optional, blank disables SOCKS5)"));
  gatewayEdit_ =
      new QLineEdit("wss://wangguofang.net/tunnel", this);
  usernameEdit_ = new QLineEdit(this);
  passwordEdit_ = new QLineEdit(this);
  passwordEdit_->setEchoMode(QLineEdit::Password);
  passwordVisibilityButton_ = new QToolButton(this);
  passwordVisibilityButton_->setText(tr("Show"));
  passwordVisibilityButton_->setCheckable(true);
  passwordVisibilityButton_->setToolTip(tr("Show password"));

  auto *passwordRow = new QWidget(this);
  auto *passwordLayout = new QHBoxLayout(passwordRow);
  passwordLayout->setContentsMargins(0, 0, 0, 0);
  passwordLayout->addWidget(passwordEdit_);
  passwordLayout->addWidget(passwordVisibilityButton_);
  customRulesSummary_ = new QLabel(this);
  customRulesEditButton_ = new QToolButton(this);
  customRulesEditButton_->setText(tr("Edit..."));
  customRulesEditButton_->setToolTip(
      tr("Edit, import or export the custom rules"));

  auto *customRulesRow = new QWidget(this);
  auto *customRulesLayout = new QHBoxLayout(customRulesRow);
  customRulesLayout->setContentsMargins(0, 0, 0, 0);
  customRulesLayout->addWidget(customRulesSummary_, 1);
  customRulesLayout->addWidget(customRulesEditButton_);

  proxyModeCombo_ = new QComboBox(this);
  proxyModeCombo_->addItem("global");
  proxyModeCombo_->addItem("auto");
  proxyModeCombo_->addItem("direct");
  proxyModeCombo_->setObjectName("proxyMode");
  auto *learningButton = new QToolButton(this);
  learningButton->setText(tr("Domain learning..."));
  learningButton->setObjectName("domainLearning");
  customRulesLayout->addWidget(learningButton);
  connect(learningButton, &QToolButton::clicked, this, &MainWindow::showLearningDialog);
  proxyModeCombo_->setCurrentText("auto");

#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
  systemProxyCheck_ = new QCheckBox(this);
  systemProxyCheck_->setObjectName("setSystemProxy");
#endif

  form->addRow(tr("Listen"), listenEdit_);
  form->addRow(tr("SOCKS5 listen"), socksListenEdit_);
  form->addRow(tr("Gateway"), gatewayEdit_);
  form->addRow(tr("Username"), usernameEdit_);
  form->addRow(tr("Password"), passwordRow);
  form->addRow(tr("Custom rules"), customRulesRow);
  form->addRow(tr("Proxy mode"), proxyModeCombo_);
#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
  tunCheck_ = new QCheckBox(tr("Enable TUN"), this);
  tunCheck_->setObjectName("tunEnabled");
#ifdef Q_OS_WIN
  tunCheck_->setToolTip(tr("First use requires administrator approval to install the TUN service."));
#else
  tunCheck_->setToolTip(tr("Requires CAP_NET_ADMIN and access to /dev/net/tun."));
#endif
  form->addRow(tr("IPv4 / IPv6"), tunCheck_);
#endif
#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
  form->addRow(tr("Set system proxy"), systemProxyCheck_);
#endif

  logView_ = new QPlainTextEdit(this);
  logView_->setReadOnly(true);
  logView_->setObjectName("proxyLog");
  logView_->setMaximumBlockCount(5000);
  connect(logView_, &QPlainTextEdit::textChanged, this, [this]() {
    QScrollBar *scrollBar = logView_->verticalScrollBar();
    scrollBar->setValue(scrollBar->maximum());
  });

  root->addLayout(form);
  root->addWidget(logView_);

  setCentralWidget(central);
  setWindowTitle("ws2tcp-local");
  setWindowIcon(applicationIcon());
  resize(720, 520);

  startAction_ = new QAction(fillPathIcon(palette(), playPath), tr("&Start"),
                             this);
  startAction_->setToolTip(tr("Start the proxy"));
  stopAction_ = new QAction(fillPathIcon(palette(), stopPath), tr("S&top"),
                            this);
  stopAction_->setToolTip(tr("Stop the proxy"));
  settingsAction_ = new QAction(settingsIcon(palette()), tr("&Settings"), this);
  settingsAction_->setToolTip(tr("Open settings"));

  auto *proxyToolBar = addToolBar(tr("Proxy"));
  proxyToolBar->setObjectName("proxyToolBar");
  proxyToolBar->setIconSize(QSize(22, 22));
  proxyToolBar->addAction(startAction_);
  proxyToolBar->addAction(stopAction_);
  proxyToolBar->addSeparator();
  proxyToolBar->addAction(settingsAction_);

  auto *proxyMenu = menuBar()->addMenu(tr("&Proxy"));
  proxyMenu->addAction(startAction_);
  proxyMenu->addAction(stopAction_);
  proxyMenu->addSeparator();
  auto *exitAction = proxyMenu->addAction(tr("E&xit"));
  exitAction->setIcon(strokePathIcon(palette(), exitPath));
  exitAction->setShortcut(QKeySequence::Quit);
  connect(exitAction, &QAction::triggered, this, &MainWindow::quitFromTray);

  // Each language's name is shown in its own script, not translated, so a
  // user can find their language even if the current UI text is unreadable
  // to them.
  auto *languageMenu = menuBar()->addMenu(tr("&Language"));
  auto *languageGroup = new QActionGroup(this);
  languageGroup->setExclusive(true);
  auto *englishLanguageAction =
      languageMenu->addAction(QStringLiteral("English"));
  englishLanguageAction->setCheckable(true);
  englishLanguageAction->setData("en_US");
  languageGroup->addAction(englishLanguageAction);
  auto *chineseLanguageAction =
      languageMenu->addAction(QStringLiteral(u"简体中文"));
  chineseLanguageAction->setCheckable(true);
  chineseLanguageAction->setData("zh_CN");
  languageGroup->addAction(chineseLanguageAction);
  connect(languageGroup, &QActionGroup::triggered, this,
          [this](QAction *action) {
            const QString newLanguage = action->data().toString();
            if (newLanguage == language_) {
              return;
            }
            language_ = newLanguage;
            saveUserSettings();
            QMessageBox::information(
                this, tr("Settings"),
                tr("The language change will take effect after you restart "
                   "ws2tcp-local."));
          });

#ifdef Q_OS_WIN
  wslMenu_ = menuBar()->addMenu(tr("&WSL"));

  auto *installWslComponentsAction =
      wslMenu_->addAction(tr("Install WSL Components"));
  installWslComponentsAction->setIcon(
      strokePathIcon(palette(), downloadPath));
  connect(installWslComponentsAction, &QAction::triggered, this,
          &MainWindow::installWslComponents);

  auto *installWslDistributionAction =
      wslMenu_->addAction(tr("Install Linux Distribution..."));
  installWslDistributionAction->setIcon(
      strokePathIcon(palette(), downloadPath));
  connect(installWslDistributionAction, &QAction::triggered, this,
          &MainWindow::installWslDistribution);

  auto *wslMirroredAction =
      wslMenu_->addAction(tr("Set WSL Networking to Mirrored"));
  wslMirroredAction->setIcon(strokePathIcon(palette(), wifiPath));
  connect(wslMirroredAction, &QAction::triggered, this,
          &MainWindow::enableWslMirroredNetworking);

  wslMenu_->addSeparator();

  auto *installNodeAction =
      wslMenu_->addAction(tr("Install Node.js (via nvm) in WSL"));
  installNodeAction->setIcon(strokePathIcon(palette(), terminalPath));
  connect(installNodeAction, &QAction::triggered, this,
          &MainWindow::installNodeViaNvm);

  auto *installOpenCodeAction =
      wslMenu_->addAction(tr("Install opencode CLI in WSL"));
  installOpenCodeAction->setIcon(strokePathIcon(palette(), terminalPath));
  connect(installOpenCodeAction, &QAction::triggered, this,
          &MainWindow::installOpenCodeCli);

  auto *installCodexAction =
      wslMenu_->addAction(tr("Install Codex CLI in WSL"));
  installCodexAction->setIcon(strokePathIcon(palette(), terminalPath));
  connect(installCodexAction, &QAction::triggered, this,
          &MainWindow::installCodexCli);

  auto *installClaudeAction =
      wslMenu_->addAction(tr("Install Claude Code CLI in WSL"));
  installClaudeAction->setIcon(strokePathIcon(palette(), terminalPath));
  connect(installClaudeAction, &QAction::triggered, this,
          &MainWindow::installClaudeCodeCli);
#endif

  auto *helpMenu = menuBar()->addMenu(tr("&Help"));
  auto *checkForUpdatesAction = helpMenu->addAction(tr("Check for &Updates..."));
  checkForUpdatesAction->setIcon(strokePathIcon(palette(), refreshPath));
  connect(checkForUpdatesAction, &QAction::triggered, this,
          &MainWindow::checkForUpdates);
  auto *aboutAction = helpMenu->addAction(tr("&About ws2tcp-local"));
  aboutAction->setIcon(glyphIcon(palette(), QChar('i')));
  connect(aboutAction, &QAction::triggered, this,
          &MainWindow::showAboutDialog);

  connect(startAction_, &QAction::triggered, this, &MainWindow::startProxy);
  connect(stopAction_, &QAction::triggered, this, &MainWindow::stopProxy);
  connect(settingsAction_, &QAction::triggered, this,
          &MainWindow::showSettingsDialog);
  connect(passwordVisibilityButton_, &QToolButton::toggled, this,
          [this](bool visible) {
            passwordEdit_->setEchoMode(visible ? QLineEdit::Normal
                                               : QLineEdit::Password);
            passwordVisibilityButton_->setText(visible ? tr("Hide")
                                                       : tr("Show"));
            passwordVisibilityButton_->setToolTip(
                visible ? tr("Hide password") : tr("Show password"));
          });
  connect(customRulesEditButton_, &QToolButton::clicked, this,
          &MainWindow::showCustomRulesDialog);
  const int logRc =
      ws2tcp_set_log_callback(&MainWindow::handleRustLog, this,
                              "ws2tcp_local=info,ws2tcp_local_ffi=info");
  if (logRc != WS2TCP_OK) {
    logMessage(tr("Failed to initialize Rust log callback"));
  }

  statusTimer_ = new QTimer(this);
  statusTimer_->setInterval(1000);
  connect(statusTimer_, &QTimer::timeout, this, &MainWindow::refreshStatus);
  statusTimer_->start();

  if (handle_ == nullptr) {
    showError(tr("Failed to create ws2tcp handle"));
    startAction_->setEnabled(false);
    stopAction_->setEnabled(false);
  }

  loadUserSettings();
#ifdef Q_OS_WIN
  // TUN is editable only while stopped. Update the preference without
  // changing Windows proxy settings or overwriting a saved manual override.
  connect(tunCheck_, &QCheckBox::toggled, this, [this](bool enabled) {
    if (enabled) systemProxyBeforeTun_ = systemProxyCheck_->isChecked();
    const QSignalBlocker blocker(systemProxyCheck_);
    systemProxyCheck_->setChecked(!enabled && systemProxyBeforeTun_);
  });
  systemProxyCheck_->setToolTip(tr("Enabling TUN clears this option. You can turn it back on while TUN is enabled. Disabling TUN restores your previous choice."));
  maybePromptWslMirroredNetworking();
#endif
  (language_ == "zh_CN" ? chineseLanguageAction : englishLanguageAction)
      ->setChecked(true);
  connect(proxyModeCombo_, &QComboBox::currentTextChanged, this,
          &MainWindow::updateProxyMode);
#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
  connect(systemProxyCheck_, &QCheckBox::toggled, this,
          &MainWindow::setSystemProxyEnabled);
#endif
  setupTrayIcon();
  refreshStatus();

  if (checkUpdatesOnStartup_) {
    // Give the window and any startup prompt time to settle first, and read
    // the setting again in case it was switched off in the meantime.
    QTimer::singleShot(kStartupUpdateCheckDelayMs, this, [this]() {
      if (checkUpdatesOnStartup_) {
        runUpdateCheck(/*startup=*/true);
      }
    });
  }
}

MainWindow::~MainWindow() {
  if (!userSettingsCleared_) {
    saveUserSettings();
  }

#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
  SystemProxy::disable(nullptr);
#endif

  if (handle_ != nullptr) {
    ws2tcp_stop(handle_);
    ws2tcp_handle_free(handle_);
  }
}

bool MainWindow::clearUserSettingsAndQuit() {
  if (handle_ != nullptr &&
      ws2tcp_status(handle_) == WS2TCP_STATUS_RUNNING) {
    stopProxy();
    if (ws2tcp_status(handle_) == WS2TCP_STATUS_RUNNING) {
      return false;
    }
  }

#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
  QString error;
  if (!SystemProxy::disable(&error)) {
    showError(tr("Unable to restore the system proxy: %1").arg(error));
    return false;
  }
  systemProxyActive_ = false;
#endif

  QSettings settings;
  settings.clear();
  settings.sync();
  if (settings.status() != QSettings::NoError) {
    showError(tr("Unable to clear user settings"));
    return false;
  }
  QFile::remove(customRulesFilePath());
  QFile::remove(learningFilePath());

  userSettingsCleared_ = true;
  allowClose_ = true;
  QApplication::quit();
  return true;
}

void MainWindow::startProxy() {
  if (handle_ == nullptr) {
    showError(tr("Failed to create ws2tcp handle"));
    return;
  }
  if (gatewayEdit_->text().trimmed().isEmpty()) {
    showError(tr("Gateway is required"));
    return;
  }

#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
  if (tunCheck_->isChecked()) {
#ifdef Q_OS_WIN
    using namespace WindowsTunService;
    const auto service = state();
    if (service == State::Unavailable) {
      showError(tr("Cannot access the Windows TUN service."));
      return;
    }
    if (service == State::Missing && !configure(this, true, true)) return;
#endif
  }
#endif

  QString customRulesPath;
  QString customRulesError;
  if (!writeCustomRulesFile(&customRulesPath, &customRulesError)) {
    showError(tr("Unable to save the custom rules: %1").arg(customRulesError));
    return;
  }

  if (learning_ && !QDir().mkpath(QFileInfo(learningFilePath()).absolutePath())) {
    showError(tr("Unable to create %1").arg(QFileInfo(learningFilePath()).absolutePath()));
    return;
  }
  const QByteArray config = buildConfigJson(customRulesPath);
  const int rc = ws2tcp_start(handle_, config.constData());
  if (rc == WS2TCP_OK) {
    // The proxy starts asynchronously and may already have stopped again (for
    // example when the gateway check fails) before the first status refresh;
    // treat it as running so that refreshStatus() reports the failure.
    wasRunning_ = true;
    lastStopFailed_ = false;
    activeListen_.clear();
    saveUserSettings();
    updateConfigurationInputs(true);
    updateRuntimeStatus(tr("Starting %1").arg(listenEdit_->text().trimmed()));
    logMessage(tr("Started"));
#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
    if (systemProxyCheck_->isChecked()) {
      setSystemProxyEnabled(true);
    }
#endif
  } else {
    appendError(tr("Start failed"));
  }
  refreshStatus();
  updateTrayActions();
}

void MainWindow::stopProxy() {
  if (handle_ == nullptr) {
    return;
  }

#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
  setSystemProxyEnabled(false);
#endif

  const int rc = ws2tcp_stop(handle_);
  if (rc == WS2TCP_OK) {
    lastStopFailed_ = false;
    activeListen_.clear();
    saveUserSettings();
    updateConfigurationInputs(false);
    updateRuntimeStatus(tr("Stopped"));
    logMessage(tr("Stopped"));
  } else {
    appendError(tr("Stop failed"));
  }
  refreshStatus();
  updateTrayActions();
}

void MainWindow::updateProxyMode(const QString &mode) {
  saveUserSettings();
  if (handle_ == nullptr ||
      ws2tcp_status(handle_) != WS2TCP_STATUS_RUNNING) {
    return;
  }

  const QByteArray modeUtf8 = mode.toUtf8();
  const int rc = ws2tcp_set_proxy_mode(handle_, modeUtf8.constData());
  if (rc == WS2TCP_OK) {
    logMessage(tr("Proxy mode changed to %1").arg(mode));
  } else {
    appendError(tr("Failed to change proxy mode"));
  }
}

void MainWindow::refreshStatus() {
  if (handle_ == nullptr) {
    updateRuntimeStatus(tr("Unavailable"));
    startAction_->setEnabled(false);
    stopAction_->setEnabled(false);
    return;
  }

  const bool running =
      ws2tcp_status(handle_) == WS2TCP_STATUS_RUNNING;
  // Update before anything below can open a modal dialog: the status timer
  // keeps firing while it is shown and must not report the same stop again.
  const bool wasRunning = wasRunning_;
  wasRunning_ = running;
  startAction_->setEnabled(!running);
  stopAction_->setEnabled(running);
  updateConfigurationInputs(running);
  updateTrayActions();

  if (wasRunning && !running) {
#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
    setSystemProxyEnabled(false);
#endif
    const QString error =
        handle_ != nullptr ? QString::fromUtf8(ws2tcp_last_error(handle_))
                           : QString();
    if (!error.isEmpty()) {
      lastStopFailed_ = true;
      logMessage(tr("Proxy stopped with error: %1").arg(error));
      updateRuntimeStatus(tr("Stopped with error"));

      // The gateway is checked when the proxy starts. Tell the user what to
      // fix instead of leaving the failure in the log only.
      const Ws2TcpErrorKind kind = ws2tcp_last_error_kind(handle_);
      if (kind == WS2TCP_ERROR_KIND_AUTH_FAILED) {
        usernameEdit_->setFocus();
        showGatewayCheckFailure(
            tr("The gateway rejected the username or password. Check the "
               "credentials and start again."));
      } else if (kind == WS2TCP_ERROR_KIND_GATEWAY_CHECK_FAILED) {
        QString message =
            tr("The gateway is not available.\n\n%1").arg(error);
        if (authMode_ == QLatin1String("token")) {
          // A gateway without token authentication (an older ws2tcp-router)
          // fails the login in the same way as an unreachable one.
          message += tr("\n\nIf the gateway is an older ws2tcp-router "
                        "without token authentication, choose the Basic "
                        "authentication method in Settings.");
        }
        showGatewayCheckFailure(message);
      }
    } else {
      updateRuntimeStatus(tr("Stopped"));
    }
  }
}

void MainWindow::showGatewayCheckFailure(const QString &message) {
  showAndActivate();
  QMessageBox::warning(this, tr("ws2tcp-local"), message);
}

void MainWindow::appendLog(QString message) {
  logMessage(message);
  updateRuntimeStatusFromLog(message);
}

void MainWindow::logMessage(const QString &message) {
  const QString timestamp =
      QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
  logView_->appendPlainText(QString("[%1] %2").arg(timestamp, message));
}

void MainWindow::showSettingsDialog() {
  QDialog dialog(this);
  dialog.setWindowTitle(tr("Settings"));

  auto *layout = new QVBoxLayout(&dialog);
  auto *form = new QFormLayout();
  auto *bufferSizeSpin = new QSpinBox(&dialog);
  bufferSizeSpin->setRange(1, 1024 * 1024);
  bufferSizeSpin->setValue(bufferSize_);
  const bool running =
      handle_ != nullptr &&
      ws2tcp_status(handle_) == WS2TCP_STATUS_RUNNING;
#ifdef Q_OS_WIN
  auto *serviceButton = new QPushButton(&dialog);
  auto refreshService = [=]() {
    using namespace WindowsTunService;
    const auto status = state();
    serviceButton->setEnabled(!running && (status == State::Missing || status == State::Stopped));
    switch (status) {
      case State::Missing: serviceButton->setText(tr("Not installed — Install")); break;
      case State::Stopped: serviceButton->setText(tr("Stopped — Uninstall")); break;
      case State::Active: serviceButton->setText(tr("Active")); break;
      case State::Unavailable: serviceButton->setText(tr("Unavailable")); break;
    }
  };
  refreshService();
  connect(serviceButton, &QPushButton::clicked, &dialog, [&]() {
    WindowsTunService::configure(&dialog, WindowsTunService::state() == WindowsTunService::State::Missing);
    refreshService();
  });
  form->addRow(tr("Windows TUN service"), serviceButton);
#endif
  bufferSizeSpin->setEnabled(!running);
  form->addRow(tr("Buffer size"), bufferSizeSpin);

  auto *timeout = new QSpinBox(&dialog);
  timeout->setRange(1, 3600);
  timeout->setValue(connectTimeout_);
  timeout->setEnabled(!running);
  form->addRow(tr("Connection timeout (seconds)"), timeout);
#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
  auto *family = new QComboBox(&dialog);
  family->addItems({"dual", "ipv4", "ipv6"});
  family->setCurrentText(fakeIpFamily_);
  family->setEnabled(!running);
  form->addRow(tr("TUN Fake-IP family"), family);
#endif
  auto *refreshIntervalSpin = new QSpinBox(&dialog);
  refreshIntervalSpin->setRange(1, 24 * 60 * 60);
  refreshIntervalSpin->setValue(refreshIntervalSeconds_);
  refreshIntervalSpin->setEnabled(!running);
  form->addRow(tr("Rule refresh seconds"), refreshIntervalSpin);

  auto *gfwlistUrlsEdit = new QPlainTextEdit(&dialog);
  gfwlistUrlsEdit->setPlainText(gfwlistUrls_.join('\n'));
  gfwlistUrlsEdit->setPlaceholderText(
      QString::fromUtf8(ws2tcp_default_gfwlist_urls()));
  gfwlistUrlsEdit->setLineWrapMode(QPlainTextEdit::NoWrap);
  gfwlistUrlsEdit->setTabChangesFocus(true);
  gfwlistUrlsEdit->setFixedHeight(
      gfwlistUrlsEdit->fontMetrics().lineSpacing() * 4 +
      2 * gfwlistUrlsEdit->frameWidth() + 8);
  gfwlistUrlsEdit->setMinimumWidth(320);
  gfwlistUrlsEdit->setEnabled(!running);
  gfwlistUrlsEdit->setToolTip(
      tr("Where to download the gfwlist from in auto proxy mode, one URL per "
         "line, tried in order until one works. URLs here replace the built-in "
         "ones, which are shown when the box is empty."));
  auto *gfwlistDefaultsButton = new QPushButton(tr("Use built-in"), &dialog);
  gfwlistDefaultsButton->setEnabled(!running);
  connect(gfwlistDefaultsButton, &QPushButton::clicked, gfwlistUrlsEdit,
          &QPlainTextEdit::clear);
  auto *gfwlistUrlsLayout = new QVBoxLayout();
  gfwlistUrlsLayout->addWidget(gfwlistUrlsEdit);
  gfwlistUrlsLayout->addWidget(gfwlistDefaultsButton, 0, Qt::AlignLeft);
  form->addRow(tr("gfwlist URLs"), gfwlistUrlsLayout);

  auto *insecureCheck = new QCheckBox(&dialog);
  insecureCheck->setChecked(insecure_);
  insecureCheck->setEnabled(!running);
  form->addRow(tr("Skip TLS certificate verification (insecure)"),
              insecureCheck);

  auto *http3Combo = new QComboBox(&dialog);
  http3Combo->addItem(tr("Off (TCP only)"), "off");
  http3Combo->addItem(tr("On (fall back to TCP)"), "on");
  http3Combo->addItem(tr("Only (no TCP fallback)"), "only");
  http3Combo->setCurrentIndex(
      http3Combo->findData(http3Mode_));
  // Unlike the other connection settings, this one can change while running.
  http3Combo->setToolTip(
      tr("Open gateway tunnels over HTTP/3 (QUIC, over UDP). On falls back to "
         "TCP when the network or the gateway does not allow it; Only makes "
         "connections fail instead. Only for wss:// gateways, and not used "
         "together with an upstream proxy."));
  form->addRow(tr("Use HTTP/3 (QUIC)"), http3Combo);

  auto *authModeCombo = new QComboBox(&dialog);
  authModeCombo->addItem(tr("Token (recommended)"), "token");
  authModeCombo->addItem(tr("Basic (compatibility, being phased out)"),
                         "basic");
  const int authModeIndex = authModeCombo->findData(authMode_);
  if (authModeIndex >= 0) {
    authModeCombo->setCurrentIndex(authModeIndex);
  }
  authModeCombo->setEnabled(!running);
  authModeCombo->setToolTip(
      tr("Token: log in once and open connections with a short-lived access "
         "token, so the password is not sent every time. Basic: send the "
         "password with every connection; only for a gateway "
         "(ws2tcp-router) that has no token authentication."));
  form->addRow(tr("Authentication"), authModeCombo);

  auto *upstreamProxyCheck = new QCheckBox(&dialog);
  upstreamProxyCheck->setChecked(upstreamProxyEnabled_);
  upstreamProxyCheck->setEnabled(!running);
  form->addRow(tr("Use upstream proxy"), upstreamProxyCheck);

  auto *upstreamProxyEdit = new QLineEdit(upstreamProxy_, &dialog);
  upstreamProxyEdit->setPlaceholderText(
      tr("http://host:port or socks5h://host:port (optional)"));
  upstreamProxyEdit->setEnabled(!running && upstreamProxyEnabled_);
  upstreamProxyEdit->setMinimumWidth(320);
  upstreamProxyEdit->setToolTip(
      tr("Send all outgoing connections through this proxy server: to the "
         "gateway, direct requests, rule list downloads and update checks. "
         "Use http:// for an HTTP proxy, socks5h:// for a SOCKS5 proxy that "
         "resolves hostnames, or socks5:// to resolve them locally. "
         "Credentials can be given as user:password@host:port, with special "
         "characters percent-encoded."));
  form->addRow(tr("Upstream proxy"), upstreamProxyEdit);
  connect(upstreamProxyCheck, &QCheckBox::toggled, upstreamProxyEdit,
          &QWidget::setEnabled);

  auto *closeBehaviorCombo = new QComboBox(&dialog);
  closeBehaviorCombo->addItem(tr("Ask every time"), "ask");
  closeBehaviorCombo->addItem(tr("Minimize to tray"), "tray");
  closeBehaviorCombo->addItem(tr("Exit application"), "exit");
  const int currentIndex = closeBehaviorCombo->findData(closeBehavior_);
  if (currentIndex >= 0) {
    closeBehaviorCombo->setCurrentIndex(currentIndex);
  }
  form->addRow(tr("When closing window"), closeBehaviorCombo);

  auto *checkUpdatesCheck = new QCheckBox(&dialog);
  checkUpdatesCheck->setChecked(checkUpdatesOnStartup_);
  form->addRow(tr("Check for updates on startup"), checkUpdatesCheck);

#ifdef Q_OS_WIN
  auto *envProxyNoticeCheck = new QCheckBox(&dialog);
  envProxyNoticeCheck->setChecked(!suppressEnvProxyNotice_);
  form->addRow(tr("Show system proxy restart reminder"), envProxyNoticeCheck);

  auto *wslRestartNoticeCheck = new QCheckBox(&dialog);
  wslRestartNoticeCheck->setChecked(!suppressWslRestartNotice_);
  form->addRow(tr("Show WSL restart reminder"), wslRestartNoticeCheck);

  auto *wslMirroredPromptCheck = new QCheckBox(&dialog);
  wslMirroredPromptCheck->setChecked(!suppressWslMirroredPrompt_);
  form->addRow(tr("Prompt to enable WSL mirrored networking on startup"),
              wslMirroredPromptCheck);
#endif

  layout->addLayout(form);

  auto *buttons = new QDialogButtonBox(
      QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, &dialog,
          [&dialog, upstreamProxyCheck, upstreamProxyEdit, http3Combo,
           gfwlistUrlsEdit]() {
    for (const QString &url : nonBlankLines(gfwlistUrlsEdit->toPlainText())) {
      if (!isGfwlistUrl(url)) {
        QMessageBox::warning(
            &dialog, tr("ws2tcp-local"),
            tr("%1 is not a gfwlist URL. Each line must be an http:// or "
               "https:// URL.")
                .arg(url));
        gfwlistUrlsEdit->setFocus();
        return;
      }
    }
    // Only an enabled proxy has to be usable; a disabled one keeps whatever
    // was typed.
    const QString text = upstreamProxyEdit->text().trimmed();
    if (upstreamProxyCheck->isChecked() &&
        (text.isEmpty() || !UpstreamProxy::isValid(text))) {
      QMessageBox::warning(
          &dialog, tr("ws2tcp-local"),
          tr("The upstream proxy must be a URL such as "
             "http://host:port, socks5h://host:port or socks5://host:port."));
      upstreamProxyEdit->setFocus();
      return;
    }
    if (http3Combo->currentData().toString() == "only" &&
        upstreamProxyCheck->isChecked()) {
      QMessageBox::warning(
          &dialog, tr("ws2tcp-local"),
          tr("HTTP/3 only cannot be used together with an upstream proxy, "
             "because QUIC cannot pass through one."));
      http3Combo->setFocus();
      return;
    }
    dialog.accept();
  });
  connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

  if (dialog.exec() == QDialog::Accepted) {
    bufferSize_ = bufferSizeSpin->value();
    upstreamProxy_ = upstreamProxyEdit->text().trimmed();
    upstreamProxyEnabled_ = upstreamProxyCheck->isChecked();
    connectTimeout_ = timeout->value();
#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
    fakeIpFamily_ = family->currentText();
#endif
    refreshIntervalSeconds_ = refreshIntervalSpin->value();
    gfwlistUrls_ = nonBlankLines(gfwlistUrlsEdit->toPlainText());
    insecure_ = insecureCheck->isChecked();
    const QString http3Mode = http3Combo->currentData().toString();
    const bool http3Changed = http3Mode_ != http3Mode;
    http3Mode_ = http3Mode;
    authMode_ = authModeCombo->currentData().toString();
    closeBehavior_ = closeBehaviorCombo->currentData().toString();
    sessionCloseBehavior_.clear();
    checkUpdatesOnStartup_ = checkUpdatesCheck->isChecked();
#ifdef Q_OS_WIN
    suppressEnvProxyNotice_ = !envProxyNoticeCheck->isChecked();
    suppressWslRestartNotice_ = !wslRestartNoticeCheck->isChecked();
    suppressWslMirroredPrompt_ = !wslMirroredPromptCheck->isChecked();
#endif
    saveUserSettings();
    if (http3Changed && running) {
      applyHttp3Mode(http3Mode);
    }
  }
}

void MainWindow::applyHttp3Mode(const QString &mode) {
  if (handle_ == nullptr ||
      ws2tcp_status(handle_) != WS2TCP_STATUS_RUNNING) {
    return;
  }

  const QByteArray modeUtf8 = mode.toUtf8();
  if (ws2tcp_set_http3_mode(handle_, modeUtf8.constData()) == WS2TCP_OK) {
    logMessage(tr("HTTP/3 mode changed to %1").arg(mode));
  } else {
    appendError(tr("Failed to change the HTTP/3 mode: %1")
                    .arg(QString::fromUtf8(ws2tcp_last_error(handle_))));
  }
}

namespace {

// The largest rules file the import accepts, far more than any real list.
constexpr qint64 kMaxRulesImportBytes = 4 * 1024 * 1024;

QString domainCountText(int count) {
  return QCoreApplication::translate("MainWindow", "%n domain(s)", nullptr,
                                     count);
}

}  // namespace

void MainWindow::updateCustomRulesSummary() {
  const int count = CustomRules::domainCount(customRules_);
  customRulesSummary_->setText(count == 0 ? tr("None") : domainCountText(count));
}

QString MainWindow::customRulesFilePath() {
  return QDir(QStandardPaths::writableLocation(
                  QStandardPaths::AppLocalDataLocation))
      .filePath(QStringLiteral("custom-domain-rules.txt"));
}

bool MainWindow::writeCustomRulesFile(QString *path, QString *error) const {
  path->clear();
  const QString filePath = customRulesFilePath();
  if (CustomRules::domainCount(customRules_) == 0) {
    QFile::remove(filePath);
    return true;
  }

  if (!QDir().mkpath(QFileInfo(filePath).absolutePath())) {
    *error = tr("Unable to create %1").arg(QFileInfo(filePath).absolutePath());
    return false;
  }
  QSaveFile file(filePath);
  if (!file.open(QIODevice::WriteOnly) ||
      file.write(CustomRules::normalized(customRules_).toUtf8()) < 0 ||
      !file.commit()) {
    *error = file.errorString();
    return false;
  }
  *path = filePath;
  return true;
}

void MainWindow::showCustomRulesDialog() {
  QDialog dialog(this);
  dialog.setWindowTitle(tr("Custom rules"));
  dialog.resize(560, 440);

  auto *layout = new QVBoxLayout(&dialog);
  auto *editor = new QPlainTextEdit(&dialog);
  editor->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
  editor->setLineWrapMode(QPlainTextEdit::NoWrap);
  // Explain the format in comments while there are no rules yet.
  editor->setPlainText(customRules_.trimmed().isEmpty()
                           ? CustomRules::exampleText()
                           : customRules_);
  layout->addWidget(editor, 1);

  auto *status = new QLabel(&dialog);
  layout->addWidget(status);
  const auto updateStatus = [editor, status]() {
    const QString text = editor->toPlainText();
    QString message = domainCountText(CustomRules::domainCount(text));
    const int ignored = CustomRules::ignoredLineCount(text);
    if (ignored > 0) {
      message += QStringLiteral("  |  ") +
                 tr("%n line(s) ignored: not a domain", nullptr, ignored);
    }
    status->setText(message);
  };
  connect(editor, &QPlainTextEdit::textChanged, &dialog, updateStatus);
  updateStatus();

  auto *buttons = new QDialogButtonBox(
      QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
  auto *importButton =
      buttons->addButton(tr("Import..."), QDialogButtonBox::ActionRole);
  auto *exportButton =
      buttons->addButton(tr("Export..."), QDialogButtonBox::ActionRole);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

  connect(importButton, &QPushButton::clicked, &dialog,
          [this, &dialog, editor]() {
    const QString filePath = QFileDialog::getOpenFileName(
        &dialog, tr("Import custom rules"), QString(),
        tr("Text files (*.txt);;All files (*)"));
    if (filePath.isEmpty()) {
      return;
    }
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
      QMessageBox::warning(&dialog, tr("ws2tcp-local"),
                           tr("Unable to read %1: %2")
                               .arg(filePath, file.errorString()));
      return;
    }
    if (file.size() > kMaxRulesImportBytes) {
      QMessageBox::warning(&dialog, tr("ws2tcp-local"),
                           tr("%1 is too large to be a rules file.")
                               .arg(filePath));
      return;
    }
    const QString incoming =
        CustomRules::normalized(QString::fromUtf8(file.readAll()));
    const int incomingCount = CustomRules::domainCount(incoming);
    if (incomingCount == 0) {
      QMessageBox::warning(&dialog, tr("ws2tcp-local"),
                           tr("%1 contains no domains, so nothing was "
                              "imported.").arg(filePath));
      return;
    }

    const QString current = editor->toPlainText();
    const int currentCount = CustomRules::domainCount(current);
    if (currentCount == 0) {
      // Nothing but the explanatory comments to lose.
      editor->setPlainText(incoming);
      return;
    }

    QMessageBox choice(QMessageBox::Question, tr("Import custom rules"),
                       tr("The file has %1 and the current rules have %2.\n\n"
                          "Merge keeps the current rules and adds the domains "
                          "that are new. Replace discards the current rules.")
                           .arg(domainCountText(incomingCount),
                                domainCountText(currentCount)),
                       QMessageBox::NoButton, &dialog);
    QPushButton *mergeButton =
        choice.addButton(tr("Merge"), QMessageBox::AcceptRole);
    QPushButton *replaceButton =
        choice.addButton(tr("Replace"), QMessageBox::DestructiveRole);
    choice.addButton(QMessageBox::Cancel);
    choice.setDefaultButton(mergeButton);
    choice.exec();

    if (choice.clickedButton() == mergeButton) {
      int added = 0;
      editor->setPlainText(CustomRules::merge(current, incoming, &added));
      QMessageBox::information(
          &dialog, tr("ws2tcp-local"),
          tr("Added %n new domain(s).", nullptr, added));
    } else if (choice.clickedButton() == replaceButton) {
      editor->setPlainText(incoming);
    }
  });

  connect(exportButton, &QPushButton::clicked, &dialog,
          [&dialog, editor]() {
    const QString defaultPath =
        QDir(QStandardPaths::writableLocation(
                 QStandardPaths::DocumentsLocation))
            .filePath(QStringLiteral("custom-domain-rules.txt"));
    const QString filePath = QFileDialog::getSaveFileName(
        &dialog, tr("Export custom rules"), defaultPath,
        tr("Text files (*.txt);;All files (*)"));
    if (filePath.isEmpty()) {
      return;
    }
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly) ||
        file.write(CustomRules::normalized(editor->toPlainText()).toUtf8()) <
            0 ||
        !file.commit()) {
      QMessageBox::warning(&dialog, tr("ws2tcp-local"),
                           tr("Unable to write %1: %2")
                               .arg(filePath, file.errorString()));
    }
  });

  if (dialog.exec() != QDialog::Accepted) {
    return;
  }
  QString text = CustomRules::normalized(editor->toPlainText());
  // Leaving the explanation untouched means there are still no rules.
  if (text == CustomRules::normalized(CustomRules::exampleText())) {
    text.clear();
  }
  customRules_ = text;
  updateCustomRulesSummary();
  saveUserSettings();
}

void MainWindow::updateConfigurationInputs(bool running) {
  const bool editable = !running;
#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
  tunCheck_->setEnabled(editable);
#endif
  listenEdit_->setEnabled(editable);
  socksListenEdit_->setEnabled(editable);
  gatewayEdit_->setEnabled(editable);
  usernameEdit_->setEnabled(editable);
  passwordEdit_->setEnabled(editable);
  passwordVisibilityButton_->setEnabled(editable);
  customRulesEditButton_->setEnabled(editable);
}

void MainWindow::showAboutDialog() {
  QMessageBox::about(
      this, tr("About ws2tcp-local"),
      tr("<h3>ws2tcp-local</h3>"
         "<p><b>Version:</b> %1</p>"
         "<p><b>Build time:</b> %2</p>"
         "<p>A Qt GUI for the ws2tcp-local WebSocket-to-TCP proxy.</p>"
         "<p><b>Repository:</b> "
         "<a href=\"https://github.com/uglykitty/ws2tcp-local-gui\">"
         "github.com/uglykitty/ws2tcp-local-gui</a><br>"
         "<b>Author:</b> Guofang Wang<br>"
         "<b>Email:</b> "
         "<a href=\"mailto:lazysoez@gmail.com\">"
         "lazysoez@gmail.com</a></p>")
          .arg(QCoreApplication::applicationVersion().toHtmlEscaped(),
               QStringLiteral(__DATE__ " " __TIME__).toHtmlEscaped()));
}

void MainWindow::checkForUpdates() {
  runUpdateCheck(/*startup=*/false);
}

void MainWindow::runUpdateCheck(bool startup) {
  if (updateCheckInProgress_) {
    return;
  }
  updateCheckInProgress_ = true;

  auto *manager = new QNetworkAccessManager(this);
  if (upstreamProxyEnabled_) {
    manager->setProxy(UpstreamProxy::toNetworkProxy(upstreamProxy_));
  }
  QNetworkRequest request{QUrl(kUpdateManifestUrl)};
  request.setHeader(QNetworkRequest::UserAgentHeader,
                     QStringLiteral("ws2tcp-local-gui/%1")
                         .arg(QCoreApplication::applicationVersion()));
  QNetworkReply *reply = manager->get(request);
  connect(reply, &QNetworkReply::finished, this,
          [this, reply, manager, startup]() {
    reply->deleteLater();
    manager->deleteLater();
    updateCheckInProgress_ = false;

    if (reply->error() != QNetworkReply::NoError) {
      if (startup) {
        logMessage(
            tr("Failed to check for updates: %1").arg(reply->errorString()));
      } else {
        QMessageBox::warning(
            this, tr("Check for Updates"),
            tr("Failed to check for updates: %1").arg(reply->errorString()));
      }
      return;
    }

    const QJsonObject manifest =
        QJsonDocument::fromJson(reply->readAll()).object();
    const QString remoteVersion =
        manifest.value(QStringLiteral("version")).toString();
    if (remoteVersion.isEmpty()) {
      if (startup) {
        logMessage(tr("Update server returned an unexpected response."));
      } else {
        QMessageBox::warning(
            this, tr("Check for Updates"),
            tr("Update server returned an unexpected response."));
      }
      return;
    }

    const QString currentVersion = QCoreApplication::applicationVersion();
    if (!isVersionNewer(remoteVersion, currentVersion)) {
      if (!startup) {
        QMessageBox::information(
            this, tr("Check for Updates"),
            tr("You are using the latest version (%1).").arg(currentVersion));
      }
      return;
    }

    QString downloadUrl;
#if defined(Q_OS_WIN)
    if (QSysInfo::buildCpuArchitecture() == QLatin1String("arm64")) {
      downloadUrl =
          manifest.value(QStringLiteral("windows_arm64_url")).toString();
    } else {
      downloadUrl =
          manifest.value(QStringLiteral("windows_x64_url")).toString();
      // Manifests published before the key was renamed only carry this one.
      if (downloadUrl.isEmpty()) {
        downloadUrl = manifest.value(QStringLiteral("windows_url")).toString();
      }
    }
#elif defined(Q_OS_MACOS)
    downloadUrl = manifest.value(QStringLiteral("macos_url")).toString();
#endif
    // There is nothing to install on this platform, so an unprompted popup
    // would only be noise.
    if (startup && downloadUrl.isEmpty()) {
      return;
    }
    const QString notesUrl =
        manifest.value(QStringLiteral("notes_url")).toString();

    QMessageBox box(this);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(tr("Update Available"));
    QString text =
        downloadUrl.isEmpty()
            ? tr("A new version %1 is available (you have %2).")
                  .arg(remoteVersion.toHtmlEscaped(),
                       currentVersion.toHtmlEscaped())
            : tr("A new version %1 is available (you have %2). Update now?")
                  .arg(remoteVersion.toHtmlEscaped(),
                       currentVersion.toHtmlEscaped());
    const QUrl notesLink(notesUrl);
    if (notesLink.scheme() == QLatin1String("https") ||
        notesLink.scheme() == QLatin1String("http")) {
      text += QStringLiteral("<p><a href=\"%1\">%2</a></p>")
                  .arg(notesLink.toEncoded(), tr("Release Notes").toHtmlEscaped());
    }
    box.setTextFormat(Qt::RichText);
    box.setText(text);

    QPushButton *yesButton = nullptr;
    QPushButton *noButton = nullptr;
    QPushButton *neverButton = nullptr;
    if (downloadUrl.isEmpty()) {
      noButton = box.addButton(tr("Close"), QMessageBox::RejectRole);
    } else {
      yesButton = box.addButton(tr("Yes"), QMessageBox::AcceptRole);
      noButton = box.addButton(tr("No"), QMessageBox::RejectRole);
      if (startup) {
        neverButton =
            box.addButton(tr("Don't remind me again"), QMessageBox::ActionRole);
        box.setInformativeText(
            tr("To stop these startup checks, click \"Don't remind me "
               "again\", or uncheck \"Check for updates on startup\" in "
               "Settings."));
      }
      box.setDefaultButton(yesButton);
    }
    box.setEscapeButton(noButton);
    box.exec();

    if (yesButton && box.clickedButton() == yesButton) {
      UpdateDownloadDialog downloadDialog(
          downloadUrl, remoteVersion,
          upstreamProxyEnabled_
              ? UpstreamProxy::toNetworkProxy(upstreamProxy_)
              : QNetworkProxy(QNetworkProxy::DefaultProxy),
          this);
      downloadDialog.exec();
      if (downloadDialog.installerLaunched()) {
        quitGracefully(false);
      }
    } else if (neverButton && box.clickedButton() == neverButton) {
      checkUpdatesOnStartup_ = false;
      saveUserSettings();
      QMessageBox::information(
          this, tr("Update Available"),
          tr("Update checks at startup are turned off. To turn them back "
             "on, open Settings and check \"Check for updates on "
             "startup\". You can still check manually from Help > Check "
             "for Updates."));
    }
  });
}

void MainWindow::toggleWindowVisibility() {
  if (isVisible()) {
    hide();
  } else {
    showAndActivate();
  }
  updateTrayActions();
}

void MainWindow::showAndActivate() {
  showNormal();
  raise();
  activateWindow();
  updateTrayActions();
}

void MainWindow::quitFromTray() {
  quitGracefully();
}

void MainWindow::quitGracefully(bool confirmIfWslBusy) {
#ifdef Q_OS_WIN
  if (confirmIfWslBusy && !confirmQuitDuringWslOperation()) {
    return;
  }
#endif
  allowClose_ = true;
  QApplication::quit();
}

void MainWindow::handleTrayActivation(
    QSystemTrayIcon::ActivationReason reason) {
  if (reason == QSystemTrayIcon::Trigger ||
      reason == QSystemTrayIcon::DoubleClick) {
    toggleWindowVisibility();
  }
}

#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
void MainWindow::setSystemProxyEnabled(bool enabled) {
  if (enabled &&
      (handle_ == nullptr ||
       ws2tcp_status(handle_) != WS2TCP_STATUS_RUNNING)) {
    systemProxyActive_ = false;
    updateTrayActions();
    return;
  }

  QString error;
  const bool ok = enabled ? SystemProxy::enable(listenEdit_->text(), &error)
                          : SystemProxy::disable(&error);
  if (!ok) {
    if (enabled) {
      systemProxyActive_ = false;
    }
    const QSignalBlocker blocker(systemProxyCheck_);
    systemProxyCheck_->setChecked(systemProxyActive_);
    logMessage(tr("System proxy error: %1").arg(error));
    showError(tr("Failed to update system proxy: %1").arg(error));
  } else {
    systemProxyActive_ = enabled;
    logMessage(enabled ? tr("System proxy enabled")
                       : tr("System proxy disabled"));
#ifdef Q_OS_WIN
    if (enabled) {
      showEnvProxyRestartNotice();
    }
#endif
  }
  updateTrayActions();
}
#endif

void MainWindow::closeEvent(QCloseEvent *event) {
  if (allowClose_) {
    event->accept();
    return;
  }

  QString behavior = closeBehavior_;
  if (behavior == "ask" && !sessionCloseBehavior_.isEmpty()) {
    behavior = sessionCloseBehavior_;
  }
  if (behavior == "ask") {
    QMessageBox messageBox(this);
    messageBox.setWindowTitle(tr("Close ws2tcp-local"));
    messageBox.setText(tr("What should happen when the window is closed?"));
    auto *minimizeButton = messageBox.addButton(
        tr("Minimize to Tray"), QMessageBox::AcceptRole);
    auto *exitButton = messageBox.addButton(
        tr("Exit"), QMessageBox::DestructiveRole);
    messageBox.addButton(QMessageBox::Cancel);
    messageBox.setDefaultButton(exitButton);
    auto *rememberCheck = new QCheckBox(tr("Remember my choice"), &messageBox);
    messageBox.setCheckBox(rememberCheck);

    // Don't block forever: the prompt also shows up while the OS is shutting
    // down, so fall back to the default (Exit) once the countdown runs out.
    constexpr int kClosePromptTimeoutSeconds = 15;
    int remaining = kClosePromptTimeoutSeconds;
    bool timedOut = false;
    const auto updateExitText = [&]() {
      exitButton->setText(tr("Exit (%1)").arg(remaining));
    };
    updateExitText();
    QTimer countdown(&messageBox);
    countdown.setInterval(1000);
    QObject::connect(&countdown, &QTimer::timeout, &messageBox, [&]() {
      if (--remaining <= 0) {
        countdown.stop();
        timedOut = true;
        exitButton->click();
        return;
      }
      updateExitText();
    });
    countdown.start();
    messageBox.exec();
    countdown.stop();
    // An automatic exit must not silently become the remembered choice.
    const bool rememberChoice = rememberCheck->isChecked() && !timedOut;

    if (messageBox.clickedButton() == minimizeButton) {
      behavior = "tray";
    } else if (messageBox.clickedButton() == exitButton) {
      behavior = "exit";
    } else {
      event->ignore();
      return;
    }

    sessionCloseBehavior_ = behavior;
    if (rememberChoice) {
      closeBehavior_ = behavior;
      QSettings settings;
      settings.setValue("ui/close_behavior", behavior);
      settings.sync();
    }
  }

  if (behavior == "exit" || trayIcon_ == nullptr || !trayIcon_->isVisible()) {
#ifdef Q_OS_WIN
    if (!confirmQuitDuringWslOperation()) {
      // Declining leaves the window open with nothing actually decided --
      // don't let this count as the session's remembered "exit" choice, or
      // the next close attempt would skip straight back to this WSL prompt
      // instead of asking again.
      sessionCloseBehavior_.clear();
      event->ignore();
      return;
    }
#endif
    allowClose_ = true;
    event->accept();
    QApplication::quit();
    return;
  }

  hide();
  updateTrayActions();
  event->ignore();
}

QByteArray MainWindow::buildConfigJson(const QString &customRulesPath) const {
  QJsonObject config;
  config["listen"] = listenEdit_->text().trimmed();
  const QString socksListen = socksListenEdit_->text().trimmed();
  if (!socksListen.isEmpty()) {
    config["socks_listen"] = socksListen;
  }
  config["gateway"] = gatewayEdit_->text().trimmed();
  config["buffer_size"] = bufferSize_;
  config["connect_timeout_secs"] = connectTimeout_;
  config["fake_ip_family"] = fakeIpFamily_;
  if (learning_) {
    config["learning"] = QJsonObject{
        {"enabled", true}, {"fallback", fallback_},
        {"direct_timeout_secs", directTimeout_}, {"min_failures", minFailures_},
        {"gateway_success_rate", successRate_ / 100.0},
        {"window_hours", windowHours_}, {"expire_days", expireDays_},
        {"file", learningFilePath()}};
  }
  config["rule_refresh_interval_secs"] = refreshIntervalSeconds_;
  if (!gfwlistUrls_.isEmpty()) {
    config["gfwlist_urls"] = QJsonArray::fromStringList(gfwlistUrls_);
  }
  config["proxy_mode"] = proxyModeCombo_->currentText();
#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
  if (tunCheck_->isChecked()) {
    QJsonObject tun;
#ifdef Q_OS_WIN
    tun["service"] = true;
#endif
    config["tun"] = tun;
  }
#endif
  config["insecure"] = insecure_;
  config["http3"] = http3Mode_;
  config["auth_mode"] = authMode_;
  if (upstreamProxyEnabled_ && !upstreamProxy_.isEmpty()) {
    config["upstream_proxy"] = upstreamProxy_;
  }
  QJsonObject headers;
  headers["User-Agent"] = QStringLiteral("ws2tcp-local-gui/%1")
                              .arg(QCoreApplication::applicationVersion());
  config["headers"] = headers;

  const QString username = usernameEdit_->text().trimmed();
  if (!username.isEmpty()) {
    config["basic_auth"] = username + ":" + passwordEdit_->text();
  }
  if (!customRulesPath.isEmpty()) {
    config["custom_domain_rules"] = customRulesPath;
  }

  return QJsonDocument(config).toJson(QJsonDocument::Compact);
}

void MainWindow::setupTrayIcon() {
  if (!QSystemTrayIcon::isSystemTrayAvailable()) {
    logMessage(tr("System tray is not available"));
    return;
  }

  trayMenu_ = new QMenu(this);
  trayStatusAction_ = trayMenu_->addAction(QString());
  trayStatusAction_->setEnabled(false);
  trayMenu_->addSeparator();
  showHideAction_ = trayMenu_->addAction(tr("Hide window"));
  trayMenu_->addAction(startAction_);
  trayMenu_->addAction(stopAction_);
#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
  traySystemProxyAction_ = trayMenu_->addAction(tr("Set system proxy"));
  traySystemProxyAction_->setCheckable(true);
#endif
  trayMenu_->addSeparator();
  quitAction_ = trayMenu_->addAction(tr("Quit"));

  trayIcon_ = new QSystemTrayIcon(applicationIcon(), this);
  trayIcon_->setToolTip("ws2tcp-local");
  trayIcon_->setContextMenu(trayMenu_);

  connect(showHideAction_, &QAction::triggered, this,
          &MainWindow::toggleWindowVisibility);
#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
  connect(traySystemProxyAction_, &QAction::toggled, systemProxyCheck_,
          &QCheckBox::setChecked);
#endif
  connect(quitAction_, &QAction::triggered, this, &MainWindow::quitFromTray);
  connect(trayIcon_, &QSystemTrayIcon::activated, this,
          &MainWindow::handleTrayActivation);

  updateTrayActions();
  trayIcon_->show();
}

void MainWindow::updateTrayStatus() {
  if (trayIcon_ == nullptr) {
    return;
  }

  const bool running =
      handle_ != nullptr && ws2tcp_status(handle_) == WS2TCP_STATUS_RUNNING;
  const TrayState state =
      running ? kTrayRunning : (lastStopFailed_ ? kTrayError : kTrayStopped);

  QString text;
  if (state == kTrayRunning) {
    text = activeListen_.isEmpty() ? tr("Running")
                                   : tr("Running on %1").arg(activeListen_);
  } else {
    text = state == kTrayError ? tr("Stopped with error") : tr("Stopped");
  }
  trayStatusAction_->setText(text);
  trayIcon_->setToolTip(QStringLiteral("ws2tcp-local: %1").arg(text));

  if (state != trayState_) {
    trayState_ = state;
    const QColor color = state == kTrayRunning ? QColor(0x2e, 0xa0, 0x43)
                         : state == kTrayError ? QColor(0xd1, 0x24, 0x2f)
                                               : QColor(0x8b, 0x94, 0x9e);
    trayIcon_->setIcon(statusBadgeIcon(applicationIcon(), color));
  }
}

void MainWindow::updateTrayActions() {
  updateTrayStatus();
  if (showHideAction_ != nullptr) {
    showHideAction_->setText(isVisible() ? tr("Hide window")
                                         : tr("Show window"));
  }

  if (handle_ == nullptr) {
    startAction_->setEnabled(false);
    stopAction_->setEnabled(false);
#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
    if (traySystemProxyAction_ != nullptr) {
      const QSignalBlocker blocker(traySystemProxyAction_);
      traySystemProxyAction_->setChecked(false);
      traySystemProxyAction_->setEnabled(false);
    }
#endif
    return;
  }

  const bool running =
      ws2tcp_status(handle_) == WS2TCP_STATUS_RUNNING;
  startAction_->setEnabled(!running);
  stopAction_->setEnabled(running);
#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
  if (traySystemProxyAction_ != nullptr) {
    const QSignalBlocker blocker(traySystemProxyAction_);
    traySystemProxyAction_->setChecked(systemProxyActive_);
    traySystemProxyAction_->setEnabled(running);
  }
#endif
}

void MainWindow::loadUserSettings() {
  QSettings settings;
  connectTimeout_ = qBound(1, settings.value("proxy/connect_timeout_secs", 10).toInt(), 3600);
  const auto family = settings.value("tun/fake_ip_family").toString();
  if (family == "ipv4" || family == "ipv6") fakeIpFamily_ = family;
  learning_ = settings.value("learning/enabled", false).toBool();
  fallback_ = settings.value("learning/fallback", true).toBool();
  directTimeout_ = qBound(1, settings.value("learning/direct_timeout_secs", 3).toInt(), 3600);
  minFailures_ = qBound(1, settings.value("learning/min_failures", 3).toInt(), 50000);
  successRate_ = qBound(1, settings.value("learning/rate_percent", 80).toInt(), 100);
  expireDays_ = qBound(1, settings.value("learning/expire_days", 7).toInt(), 365);
  windowHours_ = qBound(1, settings.value("learning/window_hours", 24).toInt(), expireDays_ * 24);

  listenEdit_->setText(
      settings.value("proxy/listen", listenEdit_->text()).toString());
  socksListenEdit_->setText(
      settings.value("proxy/socks_listen", socksListenEdit_->text())
          .toString());
  gatewayEdit_->setText(
      settings.value("proxy/gateway", gatewayEdit_->text()).toString());
  if (settings.contains("proxy/username") ||
      settings.contains("proxy/password")) {
    usernameEdit_->setText(settings.value("proxy/username").toString());
    passwordEdit_->setText(settings.value("proxy/password").toString());
  } else {
    // Migrate the former combined `username:password` setting. Split only on
    // the first colon because colons are valid password characters.
    const QString basicAuth = settings.value("proxy/basic_auth").toString();
    const qsizetype separator = basicAuth.indexOf(':');
    if (separator >= 0) {
      usernameEdit_->setText(basicAuth.left(separator));
      passwordEdit_->setText(basicAuth.mid(separator + 1));
    } else {
      usernameEdit_->setText(basicAuth);
    }
  }
  if (settings.contains("proxy/custom_rules_text")) {
    customRules_ = settings.value("proxy/custom_rules_text").toString();
  } else {
    // Migrate the former setting, the path of a rules file, by reading the
    // file into the rules that are now kept in the settings.
    const QString legacyPath =
        settings.value("proxy/custom_rules").toString().trimmed();
    if (!legacyPath.isEmpty()) {
      QFile legacyFile(legacyPath);
      if (legacyFile.open(QIODevice::ReadOnly)) {
        customRules_ =
            CustomRules::normalized(QString::fromUtf8(legacyFile.readAll()));
      } else {
        logMessage(tr("Unable to import the custom rules from %1: %2")
                       .arg(legacyPath, legacyFile.errorString()));
      }
    }
  }
  updateCustomRulesSummary();
  const int bufferSize =
      settings.value("proxy/buffer_size", bufferSize_).toInt();
  if (bufferSize >= 1 && bufferSize <= 1024 * 1024) {
    bufferSize_ = bufferSize;
  }
  const int refreshInterval =
      settings
          .value("proxy/rule_refresh_interval_secs", refreshIntervalSeconds_)
          .toInt();
  if (refreshInterval >= 1 && refreshInterval <= 24 * 60 * 60) {
    refreshIntervalSeconds_ = refreshInterval;
  }
  for (const QString &url :
       settings.value("proxy/gfwlist_urls").toStringList()) {
    if (isGfwlistUrl(url.trimmed())) {
      gfwlistUrls_ << url.trimmed();
    }
  }

#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
  tunCheck_->setChecked(settings.value("tun/enabled", false).toBool());
#endif
  const QString proxyMode =
      settings.value("proxy/proxy_mode", proxyModeCombo_->currentText())
          .toString();
  const int proxyModeIndex = proxyModeCombo_->findText(proxyMode);
  if (proxyModeIndex >= 0) {
    proxyModeCombo_->setCurrentIndex(proxyModeIndex);
  }

  const QString closeBehavior = settings.value("ui/close_behavior", "ask")
                                    .toString();
  if (closeBehavior == "ask" || closeBehavior == "tray" ||
      closeBehavior == "exit") {
    closeBehavior_ = closeBehavior;
  }

  const QString language = settings.value("ui/language", "en_US").toString();
  if (language == "en_US" || language == "zh_CN") {
    language_ = language;
  }

  insecure_ = settings.value("proxy/insecure", insecure_).toBool();
  {
    // Before the three modes, "proxy/http3" was a boolean and "proxy/http3_only"
    // a second one.
    const QString saved = settings.value("proxy/http3").toString();
    if (saved == "off" || saved == "on" || saved == "only") {
      http3Mode_ = saved;
    } else if (settings.value("proxy/http3_only", false).toBool()) {
      http3Mode_ = QStringLiteral("only");
    } else if (settings.value("proxy/http3", false).toBool()) {
      http3Mode_ = QStringLiteral("on");
    }
  }
  checkUpdatesOnStartup_ =
      settings.value("ui/check_updates_on_startup", true).toBool();
  const QString upstreamProxy =
      settings.value("proxy/upstream_proxy").toString().trimmed();
  if (UpstreamProxy::isValid(upstreamProxy)) {
    upstreamProxy_ = upstreamProxy;
  }
  // Settings saved before the switch existed enable the proxy they have.
  upstreamProxyEnabled_ =
      settings.value("proxy/upstream_proxy_enabled",
                     !upstreamProxy_.isEmpty()).toBool() &&
      !upstreamProxy_.isEmpty();
  const QString authMode =
      settings.value("proxy/auth_mode", authMode_).toString();
  if (authMode == "token" || authMode == "basic") {
    authMode_ = authMode;
  }
#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
  systemProxyCheck_->setChecked(
      settings.value("proxy/set_system_proxy", false).toBool());
#endif
#ifdef Q_OS_WIN
  if (tunCheck_->isChecked()) {
    // Older versions did not distinguish a saved preference from an override.
    const auto key = QStringLiteral("tun/system_proxy_before_tun");
    systemProxyBeforeTun_ = settings.value(key, systemProxyCheck_->isChecked()).toBool();
    if (!settings.contains(key)) systemProxyCheck_->setChecked(false);
  }
  suppressEnvProxyNotice_ =
      settings.value("ui/suppress_env_proxy_notice", false).toBool();
  suppressWslRestartNotice_ =
      settings.value("ui/suppress_wsl_restart_notice", false).toBool();
  suppressWslMirroredPrompt_ =
      settings.value("ui/suppress_wsl_mirrored_prompt", false).toBool();
#endif
}

void MainWindow::saveUserSettings() const {
  QSettings settings;

  settings.setValue("proxy/listen", listenEdit_->text());
  settings.setValue("proxy/socks_listen", socksListenEdit_->text());
  settings.setValue("proxy/gateway", gatewayEdit_->text());
  settings.setValue("proxy/username", usernameEdit_->text());
  settings.setValue("proxy/password", passwordEdit_->text());
  settings.remove("proxy/basic_auth");
  settings.setValue("proxy/custom_rules_text", customRules_);
  settings.remove("proxy/custom_rules");
  settings.setValue("proxy/buffer_size", bufferSize_);
  settings.setValue("proxy/connect_timeout_secs", connectTimeout_);
  settings.setValue("tun/fake_ip_family", fakeIpFamily_);
  settings.setValue("learning/enabled", learning_);
  settings.setValue("learning/fallback", fallback_);
  settings.setValue("learning/direct_timeout_secs", directTimeout_);
  settings.setValue("learning/min_failures", minFailures_);
  settings.setValue("learning/rate_percent", successRate_);
  settings.setValue("learning/window_hours", windowHours_);
  settings.setValue("learning/expire_days", expireDays_);
  settings.setValue("proxy/rule_refresh_interval_secs",
                    refreshIntervalSeconds_);
  settings.setValue("proxy/gfwlist_urls", gfwlistUrls_);
  settings.setValue("proxy/proxy_mode", proxyModeCombo_->currentText());
#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
  settings.setValue("tun/enabled", tunCheck_->isChecked());
  settings.remove("tun/dns_upstream");
  settings.remove("tun/dns_hijack");
  settings.remove("tun/fake_ip");
#endif
  settings.setValue("ui/close_behavior", closeBehavior_);
  settings.setValue("ui/language", language_);
  settings.setValue("proxy/insecure", insecure_);
  settings.setValue("proxy/http3", http3Mode_);
  settings.remove("proxy/http3_only");
  settings.setValue("ui/check_updates_on_startup", checkUpdatesOnStartup_);
  settings.setValue("proxy/auth_mode", authMode_);
  settings.setValue("proxy/upstream_proxy", upstreamProxy_);
  settings.setValue("proxy/upstream_proxy_enabled", upstreamProxyEnabled_);
#ifdef WS2TCP_SYSTEM_PROXY_AVAILABLE
  settings.setValue("proxy/set_system_proxy",
                    systemProxyCheck_->isChecked());
#endif
#ifdef Q_OS_WIN
  if (tunCheck_->isChecked()) {
    settings.setValue("tun/system_proxy_before_tun", systemProxyBeforeTun_);
  } else {
    settings.remove("tun/system_proxy_before_tun");
  }
  settings.setValue("ui/suppress_env_proxy_notice", suppressEnvProxyNotice_);
  settings.setValue("ui/suppress_wsl_restart_notice",
                    suppressWslRestartNotice_);
  settings.setValue("ui/suppress_wsl_mirrored_prompt",
                    suppressWslMirroredPrompt_);
#endif
}

void MainWindow::appendError(const QString &prefix) {
  const char *error = ws2tcp_last_error(handle_);
  const QString message = prefix + ": " + QString::fromUtf8(error);
  logMessage(message);
  showError(message);
}

void MainWindow::showError(const QString &message) {
  updateRuntimeStatus(message);
  QMessageBox::warning(this, tr("ws2tcp-local"), message);
}

void MainWindow::showInfo(const QString &message) {
  QMessageBox::information(this, tr("ws2tcp-local"), message);
}

void MainWindow::updateRuntimeStatus(const QString &message) {
  runtimeStatus_ = message;
  statusBar()->showMessage(runtimeStatus_);
  updateTrayStatus();
}

#ifdef Q_OS_WIN
void MainWindow::showRestartNotice(const QString &message,
                                   const QString &settingsKey,
                                   bool *suppressed) {
  if (*suppressed) {
    return;
  }

  QMessageBox messageBox(this);
  messageBox.setIcon(QMessageBox::Information);
  messageBox.setWindowTitle(tr("ws2tcp-local"));
  messageBox.setText(message);
  messageBox.addButton(QMessageBox::Ok);
  auto *dontShowAgainCheck =
      new QCheckBox(tr("Don't show this again"), &messageBox);
  messageBox.setCheckBox(dontShowAgainCheck);
  messageBox.exec();

  if (dontShowAgainCheck->isChecked()) {
    *suppressed = true;
    QSettings settings;
    settings.setValue(settingsKey, true);
    settings.sync();
  }
}

void MainWindow::showEnvProxyRestartNotice() {
  showRestartNotice(
      tr("System proxy enabled. The HTTP_PROXY, HTTPS_PROXY and ALL_PROXY "
         "user environment variables have also been set.\n\n"
         "Already-open terminals and applications won't see them until you "
         "restart the terminal (or the app)."),
      "ui/suppress_env_proxy_notice", &suppressEnvProxyNotice_);
}

void MainWindow::enableWslMirroredNetworking() {
  if (!isWslUsable()) {
    showWslNotReadyMessage();
    return;
  }
  applyMirroredNetworking();
}

MainWindow::WslState MainWindow::detectWslState() {
  // Only registry reads and one file check; no wsl.exe process. Its text
  // output is unreliable to parse (UTF-16LE with no console attached, and
  // inconsistent across Windows versions), and `wsl --status` exits 0 even
  // when no distribution is installed. docs/wsl-detection.md has what each
  // signal was measured to be in every state.
  QSettings lxss(
      QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\"
                     "CurrentVersion\\Lxss"),
      QSettings::NativeFormat);

  // Checked first: a registered default distribution is all that "ready"
  // needs, and WSL builds without C:\Program Files\WSL still register
  // their distributions here.
  const QString defaultDistro =
      lxss.value(QStringLiteral("DefaultDistribution")).toString();
  if (!defaultDistro.isEmpty() &&
      !lxss.value(defaultDistro + QStringLiteral("/DistributionName"))
           .toString()
           .isEmpty()) {
    return WslState::Ready;
  }

  // Created by the component install and removed again by the Windows
  // restart that it asks for.
  if (lxss.childGroups().contains(QStringLiteral("InstallStatus"))) {
    return WslState::RestartPending;
  }

  // The stub in System32 is identical before and after the install; only the
  // real package adds this file.
  QString programFiles = qEnvironmentVariable("ProgramW6432");
  if (programFiles.isEmpty()) {
    programFiles = qEnvironmentVariable("ProgramFiles");
  }
  if (!QFileInfo::exists(programFiles + QStringLiteral("/WSL/wsl.exe"))) {
    return WslState::NotInstalled;
  }
  return WslState::NoDistribution;
}

bool MainWindow::isWslUsable() {
  return detectWslState() == WslState::Ready;
}

bool MainWindow::confirmQuitDuringWslOperation() {
  // The WSL menu action is disabled for the duration of every WSL
  // operation (see runWslCommand/runElevatedWsl), so that's a reliable single
  // signal for "something is still running" without tracking it twice.
  if (wslMenu_ == nullptr || wslMenu_->menuAction()->isEnabled()) {
    return true;
  }

  QMessageBox messageBox(this);
  messageBox.setIcon(QMessageBox::Warning);
  messageBox.setWindowTitle(tr("ws2tcp-local"));
  messageBox.setText(
      tr("A WSL operation is still running. Quitting now will interrupt "
         "it and may leave it partially installed.\n\n"
         "Quit anyway?"));
  auto *yesButton = messageBox.addButton(QMessageBox::Yes);
  auto *noButton = messageBox.addButton(QMessageBox::No);
  messageBox.setDefaultButton(noButton);
  messageBox.exec();
  return messageBox.clickedButton() == yesButton;
}

void MainWindow::showWslNotReadyMessage() {
  showError(tr("WSL is not installed or not ready. Use \"Install WSL "
               "Components\" and then \"Install Linux Distribution\" in the "
               "WSL menu first."));
}

void MainWindow::applyMirroredNetworking() {
  QString error;
  if (!WslConfig::enableMirroredNetworking(&error)) {
    showError(tr("Failed to update .wslconfig: %1").arg(error));
    return;
  }

  showRestartNotice(
      tr("WSL networking mode set to mirrored in .wslconfig.\n\n"
         "Restart WSL (run \"wsl --shutdown\" in a terminal) for the "
         "change to take effect."),
      "ui/suppress_wsl_restart_notice", &suppressWslRestartNotice_);
}

void MainWindow::promptRestartAfterWslInstall() {
  // A fresh WSL install only takes effect after Windows itself restarts, so
  // this is deliberately not suppressible like the other restart notices.
  QMessageBox messageBox(this);
  messageBox.setIcon(QMessageBox::Question);
  messageBox.setWindowTitle(tr("ws2tcp-local"));
  messageBox.setText(
      tr("The WSL components have been installed.\n\n"
         "Windows must be restarted before WSL can be used. After "
         "restarting, choose \"Install Linux Distribution\" in the WSL menu "
         "to install a distribution.\n\n"
         "Restart now or later? If you restart now, save your work in other "
         "applications first."));
  auto *restartNowButton =
      messageBox.addButton(tr("Restart now"), QMessageBox::AcceptRole);
  auto *restartLaterButton =
      messageBox.addButton(tr("Restart later"), QMessageBox::RejectRole);
  messageBox.setDefaultButton(restartLaterButton);
  messageBox.setEscapeButton(restartLaterButton);
  messageBox.exec();

  if (messageBox.clickedButton() != restartNowButton) {
    logMessage(tr("Install WSL: restart Windows later to finish setup."));
    return;
  }

  logMessage(tr("Install WSL: restarting Windows..."));
  if (!QProcess::startDetached(QStringLiteral("shutdown.exe"),
                               {QStringLiteral("/r"), QStringLiteral("/t"),
                                QStringLiteral("0")})) {
    const QString message =
        tr("Install WSL: failed to restart Windows. Please restart it "
           "manually.");
    logMessage(message);
    showError(message);
  }
}

void MainWindow::maybePromptWslMirroredNetworking() {
  if (suppressWslMirroredPrompt_) {
    return;
  }
  if (!isWslUsable()) {
    return;
  }
  if (WslConfig::isMirroredNetworkingEnabled()) {
    return;
  }

  QMessageBox messageBox(this);
  messageBox.setIcon(QMessageBox::Question);
  messageBox.setWindowTitle(tr("ws2tcp-local"));
  messageBox.setText(
      tr("WSL is not using mirrored networking mode. Switch to mirrored "
         "mode now?\n\n"
         "This updates .wslconfig; WSL will need a restart (\"wsl "
         "--shutdown\") to apply it."));
  auto *yesButton = messageBox.addButton(QMessageBox::Yes);
  messageBox.addButton(QMessageBox::No);
  messageBox.setDefaultButton(QMessageBox::No);
  auto *dontAskAgainCheck = new QCheckBox(tr("Don't ask again"), &messageBox);
  messageBox.setCheckBox(dontAskAgainCheck);
  messageBox.exec();

  if (dontAskAgainCheck->isChecked()) {
    suppressWslMirroredPrompt_ = true;
    QSettings settings;
    settings.setValue("ui/suppress_wsl_mirrored_prompt", true);
    settings.sync();
  }

  if (messageBox.clickedButton() != yesButton) {
    return;
  }

  applyMirroredNetworking();
}

void MainWindow::runWslCommand(const QString &label,
                               const QStringList &arguments,
                               const QByteArray &stdinData,
                               std::function<void(bool)> onFinished) {
  if (wslProcess_ != nullptr) {
    const QString message =
        tr("%1: another WSL command is already running.").arg(label);
    logMessage(message);
    showError(message);
    return;
  }

  logMessage(tr("%1: starting...").arg(label));
  wslMenu_->menuAction()->setEnabled(false);

  auto *process = new QProcess(this);
  wslProcess_ = process;
  process->setProgram(QStringLiteral("wsl.exe"));
  process->setArguments(arguments);
  process->setProcessChannelMode(QProcess::MergedChannels);

  connect(process, &QProcess::readyReadStandardOutput, this,
          [this, process]() {
            const QString output =
                decodeWslOutput(process->readAllStandardOutput());
            for (const QString &line :
                 output.split('\n', Qt::SkipEmptyParts)) {
              logMessage(line.trimmed());
            }
          });
  connect(process,
          QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
          [this, process, label,
           onFinished](int exitCode, QProcess::ExitStatus status) {
            const bool success =
                status == QProcess::NormalExit && exitCode == 0;
            if (success) {
              logMessage(tr("%1: done.").arg(label));
              showInfo(tr("%1: done.").arg(label));
            } else {
              const QString message =
                  tr("%1: failed (exit code %2).").arg(label).arg(exitCode);
              logMessage(message);
              showError(message);
            }
            wslMenu_->menuAction()->setEnabled(true);
            wslProcess_ = nullptr;
            process->deleteLater();
            if (onFinished) {
              onFinished(success);
            }
          });
  connect(process, &QProcess::errorOccurred, this,
          [this, process, label, onFinished](QProcess::ProcessError error) {
            if (error != QProcess::FailedToStart) {
              // 'finished' above reports a crash or non-zero exit.
              return;
            }
            const QString message =
                tr("%1: failed to start (%2).")
                    .arg(label, process->errorString());
            logMessage(message);
            showError(message);
            wslMenu_->menuAction()->setEnabled(true);
            wslProcess_ = nullptr;
            process->deleteLater();
            if (onFinished) {
              onFinished(false);
            }
          });

  process->start();
  if (!stdinData.isEmpty()) {
    process->write(stdinData);
  }
  process->closeWriteChannel();
}

void MainWindow::runWslScript(const QString &label,
                              const QString &resourcePath,
                              const QStringList &scriptArgs,
                              std::function<void(bool)> onFinished) {
  const QByteArray script = readBundledScript(resourcePath);
  if (script.isEmpty()) {
    const QString message = tr("%1: bundled script %2 is missing or empty.")
                                 .arg(label, resourcePath);
    logMessage(message);
    showError(message);
    return;
  }

  const QString remotePath = QStringLiteral("/tmp/ws2tcp-local-%1")
                                 .arg(QFileInfo(resourcePath).fileName());
  // No double quotes anywhere in this wrapper -- wsl.exe mis-reconstructs
  // argv elements that contain embedded double quotes (see
  // readBundledScript's comment), so the actual script, which does need
  // them, travels over stdin instead of as part of this command line. The
  // brace group captures the script's real exit code so cleanup (which
  // always "succeeds") doesn't mask a failure.
  const QString wrapper =
      QStringLiteral("cat > %1 && { bash %1 %2; ec=$?; rm -f %1; exit $ec; "
                    "} || exit 1")
          .arg(remotePath, scriptArgs.join(QLatin1Char(' ')));
  runWslCommand(label,
               {QStringLiteral("bash"), QStringLiteral("-c"), wrapper},
               script, onFinished);
}

bool MainWindow::rejectIfWslBusy() {
  if (wslProcess_ == nullptr) {
    return false;
  }
  const QString message =
      tr("Install WSL: another WSL command is already running.");
  logMessage(message);
  showError(message);
  return true;
}

// Installing is two separate stages with a Windows restart in between: the
// WSL components first, then a distribution (see docs/wsl-detection.md).
// `wsl --install` alone does either one depending on the machine and reports
// the same exit code for both, so each stage is requested explicitly and its
// outcome is judged by detecting the state again, not by the exit code.
void MainWindow::installWslComponents() {
  if (rejectIfWslBusy()) {
    return;
  }

  switch (detectWslState()) {
    case WslState::NoDistribution:
    case WslState::Ready: {
      const QString message =
          tr("Install WSL: the WSL components are already installed.");
      logMessage(message);
      showInfo(message);
      return;
    }
    case WslState::RestartPending:
      logMessage(tr("Install WSL: Windows must be restarted first."));
      promptRestartAfterWslInstall();
      return;
    case WslState::NotInstalled:
      break;
  }

  logMessage(tr("Install WSL: installing the WSL components..."));
  runElevatedWsl(
      QStringLiteral("--install --no-distribution"),
      [this](unsigned long exitCode) {
        // 3010 is ERROR_SUCCESS_REBOOT_REQUIRED; either way the real outcome
        // is read from the state below.
        if (exitCode != 0 && exitCode != 3010) {
          const QString message =
              tr("Install WSL: failed (exit code %1). Check the console "
                 "window it opened for details.")
                  .arg(exitCode);
          logMessage(message);
          showError(message);
          return;
        }

        switch (detectWslState()) {
          case WslState::RestartPending:
            logMessage(tr("Install WSL: components installed."));
            promptRestartAfterWslInstall();
            break;
          case WslState::NoDistribution:
          case WslState::Ready:
            logMessage(tr("Install WSL: components installed."));
            showInfo(tr("The WSL components are installed. Use \"Install "
                        "Linux Distribution\" in the WSL menu to install a "
                        "distribution."));
            break;
          case WslState::NotInstalled: {
            const QString message =
                tr("Install WSL: the WSL components were not found after the "
                   "install finished. Check the console window it opened for "
                   "details.");
            logMessage(message);
            showError(message);
            break;
          }
        }
      });
}

void MainWindow::installWslDistribution() {
  if (rejectIfWslBusy()) {
    return;
  }

  switch (detectWslState()) {
    case WslState::Ready: {
      const QString message = tr("Install WSL: already installed and ready.");
      logMessage(message);
      showInfo(message);
      return;
    }
    case WslState::NotInstalled: {
      const QString message = tr(
          "Install WSL: install the WSL components first (WSL menu).");
      logMessage(message);
      showError(message);
      return;
    }
    case WslState::RestartPending:
      logMessage(tr("Install WSL: Windows must be restarted first."));
      promptRestartAfterWslInstall();
      return;
    case WslState::NoDistribution:
      break;
  }

  QStringList names;
  QStringList items;
  int defaultIndex = 0;
  for (const WslDistribution &distribution : kWslDistributions) {
    if (QLatin1String(distribution.name) ==
        QLatin1String(kDefaultWslDistribution)) {
      defaultIndex = static_cast<int>(names.size());
    }
    names.append(QString::fromLatin1(distribution.name));
    items.append(QString::fromUtf8(distribution.friendlyName));
  }

  bool accepted = false;
  const QString chosen = QInputDialog::getItem(
      this, tr("Install Linux Distribution"),
      tr("Choose the distribution to install:"), items, defaultIndex, false,
      &accepted);
  if (!accepted) {
    return;
  }
  // Only the predefined names reach wsl.exe's command line.
  const int index = static_cast<int>(items.indexOf(chosen));
  if (index < 0) {
    return;
  }
  const QString name = names.at(index);

  logMessage(tr("Install WSL: installing the %1 distribution...").arg(chosen));
  runElevatedWsl(
      QStringLiteral("--install -d %1 --no-launch").arg(name),
      [this, chosen](unsigned long exitCode) {
        // It exits 0 without installing anything while a restart is still
        // pending, so only the detected state says whether it worked.
        switch (detectWslState()) {
          case WslState::Ready:
            logMessage(tr("Install WSL: done."));
            showInfo(tr("WSL and the %1 distribution are installed and "
                        "ready.")
                         .arg(chosen));
            break;
          case WslState::RestartPending:
            promptRestartAfterWslInstall();
            break;
          default: {
            const QString message =
                tr("Install WSL: the %1 distribution was not installed "
                   "(exit code %2). Check the console window it opened for "
                   "details.")
                    .arg(chosen)
                    .arg(exitCode);
            logMessage(message);
            showError(message);
            break;
          }
        }
      });
}

void MainWindow::runElevatedWsl(
    const QString &parameters, std::function<void(unsigned long)> onFinished) {
  // Installing needs elevation (it enables Windows features and installs the
  // WSL package); run unelevated, as this app normally is, wsl.exe was
  // observed to bail out immediately with a generic "not installed" message
  // instead of attempting that. ShellExecuteEx's "runas" verb elevates it, at
  // the cost of not being able to stream its output back into our own
  // (non-elevated) log panel the way runWslCommand does -- so it gets its own
  // visible console instead, and we just poll for its exit code.
  logMessage(tr("Install WSL: requesting administrator privileges..."));
  wslMenu_->menuAction()->setEnabled(false);

  const std::wstring wideParameters = parameters.toStdWString();
  SHELLEXECUTEINFOW info = {};
  info.cbSize = sizeof(info);
  info.fMask = SEE_MASK_NOCLOSEPROCESS;
  info.lpVerb = L"runas";
  info.lpFile = L"wsl.exe";
  info.lpParameters = wideParameters.c_str();
  info.nShow = SW_SHOWNORMAL;

  if (!ShellExecuteExW(&info)) {
    const DWORD error = GetLastError();
    wslMenu_->menuAction()->setEnabled(true);
    QString message;
    if (error == ERROR_CANCELLED) {
      message = tr("Install WSL: cancelled (UAC prompt was declined).");
    } else {
      message = tr("Install WSL: failed to start elevated (Windows error "
                   "%1).")
                    .arg(error);
    }
    logMessage(message);
    showError(message);
    return;
  }

  const HANDLE processHandle = info.hProcess;
  auto *watcher = new QTimer(this);
  watcher->setInterval(500);
  connect(watcher, &QTimer::timeout, this,
          [this, processHandle, watcher, onFinished = std::move(onFinished)]() {
            DWORD exitCode = STILL_ACTIVE;
            if (!GetExitCodeProcess(processHandle, &exitCode) ||
                exitCode == STILL_ACTIVE) {
              return;
            }
            watcher->stop();
            watcher->deleteLater();
            CloseHandle(processHandle);
            wslMenu_->menuAction()->setEnabled(true);
            onFinished(exitCode);
          });
  watcher->start();
}

void MainWindow::installNodeViaNvm() {
  if (!isWslUsable()) {
    showWslNotReadyMessage();
    return;
  }
  runWslScript(tr("Install Node.js (nvm)"),
              QStringLiteral(":/scripts/install-node.sh"), {});
}

void MainWindow::installOpenCodeCli() {
  if (!isWslUsable()) {
    showWslNotReadyMessage();
    return;
  }
  runWslScript(tr("Install opencode CLI"),
              QStringLiteral(":/scripts/install-opencode.sh"), {});
}

void MainWindow::installCodexCli() {
  if (!isWslUsable()) {
    showWslNotReadyMessage();
    return;
  }
  runWslScript(tr("Install Codex CLI"),
              QStringLiteral(":/scripts/install-codex.sh"), {});
}

void MainWindow::installClaudeCodeCli() {
  if (!isWslUsable()) {
    showWslNotReadyMessage();
    return;
  }
  runWslScript(tr("Install Claude Code CLI"),
              QStringLiteral(":/scripts/install-claude.sh"), {});
}
#endif

void MainWindow::updateRuntimeStatusFromLog(const QString &message) {
  if (message.contains("dual-stack TUN ready")) {
    updateRuntimeStatus(tr("TUN active (IPv4 / IPv6)"));
    return;
  }
  const int listenIndex = message.indexOf("listen=");
  if (listenIndex >= 0) {
    const QString rest = message.mid(listenIndex + 7);
    const QString listen = rest.section(' ', 0, 0);
    if (!listen.isEmpty()) {
      activeListen_ = listen;
      updateRuntimeStatus(tr("Running on %1").arg(listen));
      return;
    }
  }

  if (message.contains("starting proxy listen=")) {
    const int start = message.indexOf("starting proxy listen=");
    const QString rest = message.mid(start + 22);
    const QString listen = rest.section(' ', 0, 0);
    if (!listen.isEmpty()) {
      updateRuntimeStatus(tr("Starting %1").arg(listen));
    }
  } else if (message.contains("proxy task stopped")) {
    updateRuntimeStatus(tr("Stopped"));
  } else if (message.contains("proxy task failed")) {
    updateRuntimeStatus(tr("Stopped with error"));
  }
}

void MainWindow::handleRustLog(const char *message, void *userData) {
  auto *window = static_cast<MainWindow *>(userData);
  if (window == nullptr || message == nullptr) {
    return;
  }

  const QString copied = QString::fromUtf8(message);
  QMetaObject::invokeMethod(window, "appendLog", Qt::QueuedConnection,
                            Q_ARG(QString, copied));
}
