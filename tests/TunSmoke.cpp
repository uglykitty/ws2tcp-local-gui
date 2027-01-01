// Run only in a disposable VM. This test changes machine-wide routes.
#include <QApplication>
#include <QPlainTextEdit>
#include <QSettings>
#include <QDialog>
#include <QTableWidget>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTest>
#include <QUdpSocket>
#include <QtEndian>

#include "MainWindow.h"
#ifdef Q_OS_WIN
#include "WindowsTunService.h"
#include <QComboBox>
#include <QHostInfo>
#include <QProcess>
#include <QMessageBox>
#include <QUuid>
#include <QTimer>
#include <cstdlib>
#endif

class TunSmoke : public QObject {
  Q_OBJECT
 private slots:
  void learningAndDirect() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QCoreApplication::setOrganizationName("ws2tcp-test");
    QCoreApplication::setApplicationName("learning-" + QFileInfo(dir.path()).fileName());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
    QSettings settings;
    settings.setValue("ui/check_updates_on_startup", false);
    settings.setValue("proxy/listen", "127.0.0.1:0");
    settings.setValue("proxy/gateway", "ws://127.0.0.1:1");
    settings.setValue("proxy/proxy_mode", "direct");
    settings.setValue("proxy/set_system_proxy", false);
    settings.setValue("learning/min_failures", 1);
    MainWindow window;
    auto *mode = window.findChild<QComboBox *>("proxyMode");
    QVERIFY(mode && mode->currentText() == "direct");
    QTimer::singleShot(0, &window, [&]() {
      auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      if (!dialog) return;
      auto *toggle = dialog->findChild<QCheckBox *>("learningEnabled");
      if (toggle && !toggle->isChecked()) toggle->click();
      dialog->accept();
    });
    QVERIFY(QMetaObject::invokeMethod(&window, "showLearningDialog"));
    QVERIFY(settings.value("learning/enabled").toBool());
    QFile history(MainWindow::learningFilePath());
    QVERIFY(QDir().mkpath(QFileInfo(history).absolutePath()));
    QVERIFY(history.open(QIODevice::WriteOnly | QIODevice::NewOnly));
    history.write("[{\"time\":" + QByteArray::number(QDateTime::currentSecsSinceEpoch()) +
                  R"(,"domain":"demo.example","port":443,"error":"dns","gateway":true}])");
    history.close();
    QVERIFY(QMetaObject::invokeMethod(&window, "startProxy"));
    QTRY_VERIFY(window.statusBar()->currentMessage().contains("Running"));
    bool verified = false;
    QTimer::singleShot(0, &window, [&]() {
      auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      if (!dialog) return;
      auto *table = dialog->findChild<QTableWidget *>();
      verified = table && table->rowCount() == 1 &&
                 table->item(0, 0)->text() == "demo.example:443" &&
                 table->item(0, 6)->text() == "Yes";
      dialog->reject();
    });
    QVERIFY(QMetaObject::invokeMethod(&window, "showLearningDialog"));
    QVERIFY(verified);
    mode->setCurrentText("global");
    mode->setCurrentText("direct");
    QVERIFY(QMetaObject::invokeMethod(&window, "stopProxy"));
    QVERIFY(history.remove());
    QDir().rmdir(QFileInfo(history).absolutePath());
  }

  void startAndStop() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QCoreApplication::setOrganizationName("ws2tcp-test");
    QCoreApplication::setApplicationName("tun-smoke");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
    QSettings settings;
    settings.setValue("ui/check_updates_on_startup", false);
    settings.setValue("ui/suppress_wsl_mirrored_prompt", true);
    settings.setValue("proxy/listen", "127.0.0.1:0");
    settings.setValue("tun/dns_hijack", false);
    settings.setValue("tun/fake_ip", false);
    settings.setValue("proxy/gateway", "ws://127.0.0.1:18000");
    settings.setValue("proxy/proxy_mode", "global");

#ifdef Q_OS_WIN
    // Migrate an existing installation with both options enabled.
    settings.setValue("tun/enabled", true);
    settings.setValue("proxy/set_system_proxy", true);
    {
      MainWindow legacy;
      auto *tun = legacy.findChild<QCheckBox *>("tunEnabled");
      auto *proxy = legacy.findChild<QCheckBox *>("setSystemProxy");
      QVERIFY(tun && proxy && tun->isChecked() && !proxy->isChecked());
      tun->click();
      QVERIFY(proxy->isChecked());
      tun->click();
      QVERIFY(!proxy->isChecked() && proxy->isEnabled());
    }
    {
      MainWindow restored;
      auto *tun = restored.findChild<QCheckBox *>("tunEnabled");
      auto *proxy = restored.findChild<QCheckBox *>("setSystemProxy");
      QVERIFY(tun && proxy && tun->isChecked() && !proxy->isChecked());
      tun->click();
      QVERIFY(proxy->isChecked());
      proxy->click();
      tun->click();
      proxy->click();
      QVERIFY(tun->isChecked() && proxy->isChecked());
    }
    {
      MainWindow manual;
      auto *tun = manual.findChild<QCheckBox *>("tunEnabled");
      auto *proxy = manual.findChild<QCheckBox *>("setSystemProxy");
      QVERIFY(tun && proxy && tun->isChecked() && proxy->isChecked());
      tun->click();
      QVERIFY(!proxy->isChecked());
    }
    QVERIFY(!settings.contains("tun/system_proxy_before_tun"));
    // Optional local fixture with example.com proxied and baidu.com direct.
    const auto rulesUrl = qEnvironmentVariable("WS2TCP_TEST_AUTO_RULES_URL");
    if (!rulesUrl.isEmpty()) {
      settings.setValue("proxy/proxy_mode", "auto");
      settings.setValue("proxy/gfwlist_urls", QStringList{rulesUrl});
    }
#endif
    MainWindow window;
    window.show();
    auto *tun = window.findChild<QCheckBox *>("tunEnabled");
    auto *dns = window.findChild<QCheckBox *>("tunDnsHijack");
    auto *fake = window.findChild<QCheckBox *>("tunFakeIp");
    QVERIFY(tun && !dns && !fake);
    QVERIFY(!tun->isChecked());
    tun->click();
#ifdef Q_OS_WIN
    if (WindowsTunService::state() == WindowsTunService::State::Missing) {
      bool prompted = false;
      QTimer::singleShot(0, &window, [&]() {
        if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
          prompted = box->windowTitle() == "Windows TUN service";
          box->reject();
        }
      });
      QVERIFY(QMetaObject::invokeMethod(&window, "startProxy"));
      QVERIFY(prompted && tun->isEnabled());
      QVERIFY(WindowsTunService::state() == WindowsTunService::State::Missing);
      tun->click();
      QVERIFY(QMetaObject::invokeMethod(&window, "startProxy"));
      QTRY_VERIFY(window.statusBar()->currentMessage().contains("Running"));
      QVERIFY(QMetaObject::invokeMethod(&window, "stopProxy"));
      return;
    }
#endif
    QVERIFY(QMetaObject::invokeMethod(&window, "startProxy"));
    QTRY_VERIFY_WITH_TIMEOUT(
        window.statusBar()->currentMessage().contains("TUN active"), 15000);
    QVERIFY(!tun->isEnabled());
    QUdpSocket client;
    // Linux exempts the service UID. Select the explicit TUN source rule.
    QVERIFY(client.bind(QHostAddress("198.18.0.1"), 0));
    const auto query = QByteArray::fromHex(
        "abcd01000001000000000000076578616d706c6503636f6d0000010001");
    QCOMPARE(client.writeDatagram(query, QHostAddress("198.18.0.2"), 53),
             query.size());
    QTRY_VERIFY_WITH_TIMEOUT(client.hasPendingDatagrams(), 3000);
    QByteArray answer(client.pendingDatagramSize(), 0);
    QCOMPARE(client.readDatagram(answer.data(), answer.size()), answer.size());
    QCOMPARE(answer.left(2), query.left(2));
    QVERIFY(answer.size() >= 16);
    const QHostAddress ip(
        qFromBigEndian<quint32>(answer.constData() + answer.size() - 4));
    QVERIFY(ip.isInSubnet(QHostAddress("198.18.0.0"), 15));
    auto *log = window.findChild<QPlainTextEdit *>("proxyLog");
    QVERIFY(log);
    QTRY_VERIFY(log->toPlainText().contains("DNS example.com. A "));
    QVERIFY(log->toPlainText().contains("source=fake-ip"));
    QVERIFY(log->toPlainText().contains("addresses=" + ip.toString()));
#ifdef Q_OS_WIN
    QVERIFY(WindowsTunService::state() == WindowsTunService::State::Active);
    // Exercise Windows resolver selection without specifying a DNS server.
    const auto host = QUuid::createUuid().toString(QUuid::WithoutBraces) +
                      QStringLiteral(".example.com.");
    const auto lookup = QHostInfo::fromName(host);
    QVERIFY2(lookup.error() == QHostInfo::NoError, qPrintable(lookup.errorString()));
    bool receivedFakeIp = false;
    bool receivedFakeIp6 = false;
    for (const auto &address : lookup.addresses()) {
      if (address.isInSubnet(QHostAddress("fd53:7773:3274::"), 111))
        receivedFakeIp6 = true;
      if (address.isInSubnet(QHostAddress("198.18.0.0"), 15))
        receivedFakeIp = true;
    }
    QVERIFY(receivedFakeIp);
    QVERIFY(receivedFakeIp6);
    if (!rulesUrl.isEmpty()) {
      const auto direct = QHostInfo::fromName("www.baidu.com.");
      QVERIFY2(direct.error() == QHostInfo::NoError, qPrintable(direct.errorString()));
      QVERIFY(!direct.addresses().isEmpty());
      for (const auto &address : direct.addresses()) {
        qInfo() << "Direct DNS" << address;
        QVERIFY(address.isInSubnet(QHostAddress("198.18.0.0"), 15) ||
                address.isInSubnet(QHostAddress("fd53:7773:3274::"), 111));
      }
    }
    const auto checkRoutes = [](bool global) {
      QProcess proc;
      proc.start("powershell.exe", {"-NoProfile", "-Command",
          "Get-NetRoute -InterfaceAlias ws2tcp-local | Select-Object -ExpandProperty DestinationPrefix"});
      if (!proc.waitForFinished(10000) || proc.exitCode() != 0) return false;
      const auto routes = proc.readAllStandardOutput().replace("\r", "").split('\n');
      qInfo() << "Wintun routes" << routes;
      if (!routes.contains("198.18.0.0/15") || !routes.contains("fd53:7773:3274::/111"))
        return false;
      for (const auto *prefix : {"0.0.0.0/1", "128.0.0.0/1", "::/1", "8000::/1"})
        if (routes.contains(prefix) != global) return false;
      return true;
    };
    QVERIFY(checkRoutes(rulesUrl.isEmpty()));
    if (!rulesUrl.isEmpty()) {
      QComboBox *mode = nullptr;
      for (auto *box : window.findChildren<QComboBox *>())
        if (box->findText("global") >= 0 && box->findText("auto") >= 0) mode = box;
      QVERIFY(mode);
      mode->setCurrentText("global");
      QTRY_VERIFY_WITH_TIMEOUT(checkRoutes(true), 12000);
      mode->setCurrentText("auto");
      QTRY_VERIFY_WITH_TIMEOUT(checkRoutes(false), 12000);
    }
    // Exercise pipe teardown without running any GUI or FFI destructors.
    if (qEnvironmentVariableIsSet("WS2TCP_TEST_ABRUPT_EXIT")) std::_Exit(42);
#endif
    QVERIFY(QMetaObject::invokeMethod(&window, "stopProxy"));
#ifdef Q_OS_WIN
    QTRY_VERIFY_WITH_TIMEOUT(WindowsTunService::state() == WindowsTunService::State::Stopped, 10000);
#endif
    QVERIFY(tun->isEnabled());
    QVERIFY(settings.value("tun/enabled").toBool());
    QVERIFY(!settings.contains("tun/dns_hijack"));
    QVERIFY(!settings.contains("tun/dns_upstream"));
    QVERIFY(!settings.contains("tun/fake_ip"));
    tun->click();
    QVERIFY(QMetaObject::invokeMethod(&window, "startProxy"));
    QTRY_VERIFY(window.statusBar()->currentMessage().contains("Running"));
    QVERIFY(QMetaObject::invokeMethod(&window, "stopProxy"));
    QVERIFY(!settings.value("tun/enabled").toBool());
  }
};

QTEST_MAIN(TunSmoke)
#include "TunSmoke.moc"
