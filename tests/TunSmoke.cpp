// Run only in a disposable VM. This test changes machine-wide routes.
#include <QApplication>
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTest>
#include <QUdpSocket>
#include <QtEndian>

#include "MainWindow.h"
#ifdef Q_OS_WIN
#include "WindowsTunService.h"
#include <QMessageBox>
#include <QTimer>
#include <cstdlib>
#endif

class TunSmoke : public QObject {
  Q_OBJECT
 private slots:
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
    settings.setValue("proxy/gateway", "ws://127.0.0.1:18000");
    settings.setValue("proxy/proxy_mode", "global");

    MainWindow window;
    window.show();
    auto *tun = window.findChild<QCheckBox *>("tunEnabled");
    auto *dns = window.findChild<QCheckBox *>("tunDnsHijack");
    auto *fake = window.findChild<QCheckBox *>("tunFakeIp");
    QVERIFY(tun && dns && fake);
    QVERIFY(!tun->isChecked() && !dns->isEnabled());
    tun->click();
    QVERIFY(dns->isEnabled() && fake->isEnabled());
    fake->click();
    QVERIFY(dns->isChecked() && !dns->isEnabled());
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
    QVERIFY(!tun->isEnabled() && !fake->isEnabled() && !dns->isEnabled());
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
#ifdef Q_OS_WIN
    QVERIFY(WindowsTunService::state() == WindowsTunService::State::Active);
    // Exercise pipe teardown without running any GUI or FFI destructors.
    if (qEnvironmentVariableIsSet("WS2TCP_TEST_ABRUPT_EXIT")) std::_Exit(42);
#endif
    QVERIFY(QMetaObject::invokeMethod(&window, "stopProxy"));
#ifdef Q_OS_WIN
    QTRY_VERIFY_WITH_TIMEOUT(WindowsTunService::state() == WindowsTunService::State::Stopped, 10000);
#endif
    QVERIFY(tun->isEnabled() && !dns->isEnabled());
    QVERIFY(settings.value("tun/enabled").toBool());
    QVERIFY(settings.value("tun/dns_hijack").toBool());
    QVERIFY(!settings.contains("tun/dns_upstream"));
    QVERIFY(settings.value("tun/fake_ip").toBool());
    tun->click();
    QVERIFY(!dns->isEnabled() && !fake->isEnabled());
    QVERIFY(QMetaObject::invokeMethod(&window, "startProxy"));
    QTRY_VERIFY(window.statusBar()->currentMessage().contains("Running"));
    QVERIFY(QMetaObject::invokeMethod(&window, "stopProxy"));
    QVERIFY(!settings.value("tun/enabled").toBool());
  }
};

QTEST_MAIN(TunSmoke)
#include "TunSmoke.moc"
