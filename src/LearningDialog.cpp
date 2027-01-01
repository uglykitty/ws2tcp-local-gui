#include "MainWindow.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QMap>
#include <QFormLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QSpinBox>
#include <QTableWidget>
#include <QTabWidget>
#include <QVBoxLayout>

QString MainWindow::learningFilePath() {
  return QFileInfo(customRulesFilePath()).dir().filePath("learned-domains.json");
}

void MainWindow::showLearningDialog() {
  const bool running = handle_ && ws2tcp_status(handle_) == WS2TCP_STATUS_RUNNING;
  const bool available = running && learning_;
  QDialog dialog(this);
  dialog.setWindowTitle(tr("Domain learning"));
  dialog.resize(850, 495);
  auto *layout = new QVBoxLayout(&dialog);
  auto *tabs = new QTabWidget(&dialog);
  layout->addWidget(tabs);

  auto *options = new QWidget(tabs);
  auto *form = new QFormLayout(options);
  auto *notice = new QLabel(tr("In auto mode, record direct TCP results locally. "
                               "Fallback may send unresolved names to the gateway. "
                               "Rules are never changed automatically."), options);
  notice->setWordWrap(true);
  form->addRow(notice);
  auto *enabled = new QCheckBox(tr("Enable domain learning"), options);
  enabled->setObjectName("learningEnabled");
  enabled->setChecked(learning_);
  form->addRow(enabled);
  auto *fallback = new QCheckBox(tr("Retry failed connections through the gateway"), options);
  fallback->setChecked(fallback_);
  form->addRow(fallback);
  auto spin = [&](const QString &label, int value, int maximum) {
    auto *input = new QSpinBox(options);
    input->setRange(1, maximum);
    input->setValue(value);
    form->addRow(label, input);
    return input;
  };
  auto *timeout = spin(tr("Direct timeout (seconds)"), directTimeout_, 3600);
  auto *failures = spin(tr("Minimum failures"), minFailures_, 50000);
  auto *rate = spin(tr("Minimum gateway success (%)"), successRate_, 100);
  auto *days = spin(tr("Retention (days)"), expireDays_, 365);
  auto *hours = spin(tr("Observation window (hours)"), windowHours_, expireDays_ * 24);
  connect(days, &QSpinBox::valueChanged, hours, [hours](int n) {
    hours->setMaximum(n * 24);
  });
  auto *location = new QLabel(learningFilePath(), options);
  location->setWordWrap(true);
  location->setTextInteractionFlags(Qt::TextSelectableByMouse);
  form->addRow(tr("Data file"), location);
  auto updateOptions = [=]() {
    enabled->setEnabled(!running);
    const bool edit = !running && enabled->isChecked();
    fallback->setEnabled(edit);
    for (auto *field : {timeout, failures, rate, days, hours})
      field->setEnabled(edit);
  };
  connect(enabled, &QCheckBox::toggled, options, updateOptions);
  updateOptions();
  if (running)
    form->addRow(new QLabel(tr("Stop the proxy before changing these settings."), options));
  tabs->addTab(options, tr("Settings"));

  auto *results = new QWidget(tabs);
  auto *reportLayout = new QVBoxLayout(results);
  auto *summary = new QLabel(results);
  summary->setWordWrap(true);
  summary->setTextFormat(Qt::PlainText);
  reportLayout->addWidget(summary);
  auto *table = new QTableWidget(0, 8, results);
  table->setHorizontalHeaderLabels({tr("Domain:port"), tr("Direct OK"), tr("Direct failed"),
                                    tr("Gateway OK"), tr("Gateway failed"), tr("Rate"),
                                    tr("Candidate"), tr("Last error")});
  table->verticalHeader()->hide();
  table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table->setSelectionBehavior(QAbstractItemView::SelectRows);
  table->setAlternatingRowColors(true);
  reportLayout->addWidget(table);
  auto *actions = new QDialogButtonBox(results);
  auto *refresh = actions->addButton(tr("Refresh"), QDialogButtonBox::ActionRole);
  auto *save = actions->addButton(tr("Export candidates..."), QDialogButtonBox::ActionRole);
  auto *clear = actions->addButton(tr("Clear history"), QDialogButtonBox::DestructiveRole);
  reportLayout->addWidget(actions);
  tabs->addTab(results, tr("Observations"));
  auto report = [&](const char *action, QString &out) {
    const char *data = ws2tcp_learning_report(handle_, action);
    if (!data) {
      QMessageBox::warning(&dialog, dialog.windowTitle(),
                           QString::fromUtf8(ws2tcp_last_error(handle_)));
      return false;
    }
    out = QString::fromUtf8(data);
    return true;
  };
  auto reload = [&]() {
    QString stats, rows;
    if (!report("stats", stats) || !report("list", rows)) return;
    QMap<QString, int> counts;
    for (const auto &pair : stats.simplified().split(' '))
      counts.insert(pair.section('=', 0, 0), pair.section('=', 1).toInt());
    summary->setText(tr("Last %1 h   ·   Direct %2 OK / %3 failed   ·   Gateway %4 OK / %5 failed   ·   %6 candidates")
                         .arg(counts["window_hours"]).arg(counts["direct_ok"])
                         .arg(counts["direct_failed"]).arg(counts["gateway_ok"])
                         .arg(counts["gateway_failed"]).arg(counts["candidates"]));
    save->setEnabled(counts["candidates"] > 0);
    const auto lines = rows.split('\n', Qt::SkipEmptyParts);
    table->setSortingEnabled(false);
    table->setRowCount(0);
    for (qsizetype i = 1; i < lines.size(); ++i) {
      const auto fields = lines[i].split('\t');
      if (fields.size() != 8) continue;
      const int row = table->rowCount();
      table->insertRow(row);
      for (int col = 0; col < 8; ++col) {
        auto *item = new QTableWidgetItem(fields[col]);
        if (col >= 1 && col <= 4)
          item->setData(Qt::DisplayRole, fields[col].toInt());
        if (col == 6)
          item->setText(fields[col] == "true" ? tr("Yes") : tr("No"));
        table->setItem(row, col, item);
      }
    }
    table->setSortingEnabled(true);
    table->sortItems(2, Qt::DescendingOrder);
  };
  connect(refresh, &QPushButton::clicked, &dialog, reload);
  connect(clear, &QPushButton::clicked, &dialog, [&]() {
    if (QMessageBox::question(&dialog, dialog.windowTitle(),
          tr("Delete all recorded observations? Custom rules will be kept."),
          QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
      return;
    QString reply;
    if (report("clear", reply)) reload();
  });
  connect(save, &QPushButton::clicked, &dialog, [&]() {
    QString text;
    if (!report("export", text)) return;
    if (text.isEmpty()) { reload(); return; }
    const auto path = QFileDialog::getSaveFileName(&dialog, tr("Export candidates"),
                                                   "candidates.txt");
    if (path.isEmpty()) return;
    if (QFileInfo(path) == QFileInfo(learningFilePath()) ||
        QFileInfo(path) == QFileInfo(customRulesFilePath())) {
      QMessageBox::warning(&dialog, dialog.windowTitle(), tr("Choose a separate export file."));
      return;
    }
    QSaveFile file(path);
    const auto data = text.toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit())
      QMessageBox::warning(&dialog, dialog.windowTitle(), file.errorString());
  });
  if (available) {
    tabs->setCurrentWidget(results);
    reload();
  } else {
    actions->setEnabled(false);
    summary->setText(tr("Enable learning and start the proxy to view observations."));
  }
  auto *buttons = new QDialogButtonBox(&dialog);
  if (running)
    buttons->setStandardButtons(QDialogButtonBox::Close);
  else
    buttons->setStandardButtons(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  if (dialog.exec() == QDialog::Accepted && !running) {
    learning_ = enabled->isChecked();
    fallback_ = fallback->isChecked();
    directTimeout_ = timeout->value();
    minFailures_ = failures->value();
    successRate_ = rate->value();
    expireDays_ = days->value();
    windowHours_ = hours->value();
    saveUserSettings();
  }
}
