// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: точка входу GUI; режими --smoke-test і --screenshots <тека>.

#include <cstdio>
#include <string>

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QStringList>
#include <QStyle>
#include <QTabWidget>
#include <QTableWidget>

#include "about_dialog.h"
#include "amount_dialog.h"
#include "bank_system.h"
#include "client_dialog.h"
#include "cout_capture.h"
#include "exceptions.h"
#include "financial_product.h"
#include "main_window.h"
#include "order_dialog.h"
#include "product_dialog.h"
#include "qt_helpers.h"
#include "section_window.h"
#include "service.h"

namespace {

void Report(const QString& text) {
  std::fprintf(stderr, "%s\n", text.toUtf8().constData());
  std::fflush(stderr);
}

bool ApplyTheme(QApplication* app) {
  // ЛР8 п.2: Fusion – однакова основа на всіх версіях Windows, поверх неї
  // єдиний файл стилів theme.qss з ресурсів.
  QApplication::setStyle(QStringLiteral("Fusion"));
  app->setFont(QFont(QStringLiteral("Segoe UI"), 10));
  QFile theme(QStringLiteral(":/theme.qss"));
  if (!theme.open(QIODevice::ReadOnly | QIODevice::Text)) return false;
  app->setStyleSheet(QString::fromUtf8(theme.readAll()));
  return true;
}

void Settle() {
  for (int i = 0; i < 5; ++i) QApplication::processEvents();
}

// Перевірка без участі людини: усі вікна відкриваються й закриваються,
// продукт записується і читається за кириличним шляхом, FileError ловиться.
int RunSmokeTest(MainWindow* window) {
  for (int s = MainWindow::kClients; s < MainWindow::kSectionCount; ++s) {
    if (window->OpenSection(static_cast<MainWindow::Section>(s)) == nullptr) {
      Report(QStringLiteral("FAIL: вікно розділу %1 не відкрилося").arg(s));
      return 1;
    }
    Settle();
  }
  const QString dir = QDir::temp().filePath(QStringLiteral("ЛР8 перевірка"));
  QDir().mkpath(dir);
  const QString path = QDir(dir).filePath(QStringLiteral("продукт.txt"));
  const std::string native = ToStd(QDir::toNativeSeparators(path));
  {
    CoutCapture quiet;
    try {
      FinancialProduct& product = window->bank()->products()[0];
      WriteProduct(product, native);
      ReadProduct(product, native);
    } catch (const std::exception& error) {
      Report(QStringLiteral("FAIL: файл продукту: ") + ToQ(error.what()));
      return 1;
    }
    try {
      ReadProduct(window->bank()->products()[0], native + ".немає");
      Report(QStringLiteral("FAIL: очікувався FileError"));
      return 1;
    } catch (const FileError&) {
    }
    BankSystem& bank = *window->bank();
    const std::size_t payments = bank.payments().Size();
    const int combined = bank.CombineOrders(101, 102).id();
    bank.DiscountOrder(combined, 100.0);
    if (!bank.PayOrder(combined, 4, PaymentType::kCard) ||
        bank.payments().Size() != payments + 1) {
      Report(QStringLiteral("FAIL: оплата об'єднаного замовлення"));
      return 1;
    }
    try {
      bank.products().Service_Dinamic(1e9);
      Report(QStringLiteral("FAIL: очікувався NotFoundError"));
      return 1;
    } catch (const NotFoundError&) {
    }
  }
  QFile::remove(path);
  QDir().rmdir(dir);
  window->close();
  Settle();
  Report(QStringLiteral("OK: %1 вікон, файл «%2» записано й прочитано, "
                        "замовлення об'єднано й оплачено, FileError і "
                        "NotFoundError перехоплено")
             .arg(MainWindow::kSectionCount)
             .arg(path));
  return 0;
}

bool Save(QWidget* widget, const QString& dir, const QString& name) {
  Settle();
  const QString file = QDir(dir).filePath(name + QStringLiteral(".png"));
  const bool ok = widget->grab().save(file);
  Report((ok ? QStringLiteral("saved ") : QStringLiteral("FAIL ")) + file);
  return ok;
}

void SelectFirstRow(QWidget* window, const char* table_name) {
  if (auto* table = window->findChild<QTableWidget*>(table_name))
    table->selectRow(0);
}

int SaveScreenshots(MainWindow* window, const QString& dir) {
  QDir().mkpath(dir);
  bool ok = Save(window, dir, QStringLiteral("01_main_window"));
  const struct {
    MainWindow::Section section;
    const char* file;
    const char* table;
  } kSections[] = {
      {MainWindow::kClients, "02_clients", "clients_table"},
      {MainWindow::kProducts, "03_products", "products_table"},
      {MainWindow::kOrders, "04_orders", "orders_table"},
      {MainWindow::kAdministrator, "06_administrator", nullptr},
      {MainWindow::kAnalytics, "07_analytics", nullptr},
      {MainWindow::kFiles, "08_files", nullptr},
  };
  for (const auto& item : kSections) {
    SectionWindow* section = window->OpenSection(item.section);
    if (item.table != nullptr) SelectFirstRow(section, item.table);
    ok = Save(section, dir, QString::fromLatin1(item.file)) && ok;
    if (item.section == MainWindow::kOrders) {
      if (auto* tabs = section->findChild<QTabWidget*>("sections_tabs")) {
        tabs->setCurrentIndex(1);
        ok = Save(section, dir, QStringLiteral("05_payments_history")) && ok;
        tabs->setCurrentIndex(0);
      }
    }
  }

  ClientDialog client_dialog(window->bank()->NextAccountNumber(),
                             window->bank()->NextCardNumber(), window);
  client_dialog.findChild<QLineEdit*>("first_name_edit")
      ->setText(QStringLiteral("Тарас"));
  client_dialog.show();
  ok = Save(&client_dialog, dir, QStringLiteral("09_client_dialog")) && ok;

  ProductDialog product_dialog(window);
  product_dialog.show();
  ok = Save(&product_dialog, dir, QStringLiteral("10_product_dialog")) && ok;
  product_dialog.findChild<QComboBox*>("type_combo")->setCurrentIndex(6);
  product_dialog.adjustSize();
  ok = Save(&product_dialog, dir,
            QStringLiteral("11_product_dialog_premium")) &&
       ok;

  AmountDialog amount_dialog(window);
  amount_dialog.Configure(QStringLiteral("Переказ коштів"),
                          QStringLiteral("Відправник: Олена Шевченко."), 0.0,
                          1000000.0, 1000.0, QStringLiteral(" грн"));
  amount_dialog.SetRecipients({{QStringLiteral("Андрій Коваль"), 2},
                               {QStringLiteral("Марія Бондар"), 3}});
  amount_dialog.SetModes({QStringLiteral("З рахунку, комісія 1,5 %"),
                          QStringLiteral("З картки, комісія 1 %")});
  amount_dialog.SetHint(QStringLiteral("Комісію сплачує відправник."));
  amount_dialog.show();
  ok = Save(&amount_dialog, dir, QStringLiteral("12_amount_dialog")) && ok;

  OrderDialog order_dialog(window);
  order_dialog.show();
  ok = Save(&order_dialog, dir, QStringLiteral("13_order_dialog")) && ok;

  AboutDialog about_dialog(window);
  about_dialog.show();
  ok = Save(&about_dialog, dir, QStringLiteral("14_about_dialog")) && ok;

  QMessageBox error_box(QMessageBox::Warning,
                        QStringLiteral("Помилка файлу (FileError)"),
                        QStringLiteral("Не вдалося виконати дію «Завантаження "
                                       "продукту №1 з файлу»."),
                        QMessageBox::Ok, window);
  error_box.setInformativeText(QStringLiteral(
      "Причина: у файлі продукт типу «Insurance», а очікувався "
      "«CurrentAccount»"));
  SetBoxIcon(&error_box, "warning");
  error_box.show();
  ok = Save(&error_box, dir, QStringLiteral("15_error_message")) && ok;
  return ok ? 0 : 1;
}

}  // namespace

int main(int argc, char* argv[]) {
  QApplication app(argc, argv);
  QApplication::setApplicationName(QStringLiteral("Система Платежі"));
  // ЛР8 п.2: українська локаль – кома в сумах у полях QDoubleSpinBox.
  QLocale::setDefault(QLocale(QLocale::Ukrainian, QLocale::Ukraine));
  if (!ApplyTheme(&app)) Report(QStringLiteral("theme.qss не знайдено"));

  MainWindow window;
  window.show();

  const QStringList args = QApplication::arguments();
  if (args.contains(QStringLiteral("--smoke-test")))
    return RunSmokeTest(&window);
  const int shots =
      static_cast<int>(args.indexOf(QStringLiteral("--screenshots")));
  if (shots > 0 && shots + 1 < args.size())
    return SaveScreenshots(&window, args.at(shots + 1));
  return app.exec();
}
