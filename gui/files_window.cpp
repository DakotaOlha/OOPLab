// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація вікна «Файли продуктів».

#include "files_window.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeySequence>
#include <QShortcut>
#include <QStandardPaths>

#include "bank_system.h"
#include "financial_product.h"
#include "qt_helpers.h"
#include "service.h"
#include "ui_files_window.h"

namespace {

constexpr char kFilter[] = "Текстові файли (*.txt);;Усі файли (*)";

// ЛР8 п.1: шлях передається в std::ofstream як UTF-8; кириличні шляхи
// працюють завдяки маніфесту з activeCodePage UTF-8 (gui/resources/app.rc).
std::string NativePath(const QString& path) {
  return ToStd(QDir::toNativeSeparators(path));
}

}  // namespace

FilesWindow::FilesWindow(BankSystem* bank, QWidget* parent)
    : SectionWindow(bank, parent),
      ui_(std::make_unique<Ui::FilesWindow>()),
      last_dir_(QStandardPaths::writableLocation(
          QStandardPaths::DocumentsLocation)) {
  ui_->setupUi(this);
  ui_->result_label->hide();

  connect(ui_->save_button, &QPushButton::clicked, this,
          &FilesWindow::SaveProduct);
  connect(ui_->load_button, &QPushButton::clicked, this,
          &FilesWindow::LoadProduct);
  connect(ui_->service_button, &QPushButton::clicked, this,
          &FilesWindow::RunService);
  connect(ui_->close_button, &QPushButton::clicked, this, &QWidget::close);
  connect(ui_->product_combo, &QComboBox::currentIndexChanged, this,
          &FilesWindow::UpdateProductInfo);
  auto* save_shortcut = new QShortcut(QKeySequence::Save, this);
  connect(save_shortcut, &QShortcut::activated, this,
          &FilesWindow::SaveProduct);
  auto* open_shortcut = new QShortcut(QKeySequence::Open, this);
  connect(open_shortcut, &QShortcut::activated, this,
          &FilesWindow::LoadProduct);

  Refresh();
}

FilesWindow::~FilesWindow() = default;

void FilesWindow::Refresh() {
  const int current = ui_->product_combo->currentData().toInt();
  ui_->product_combo->blockSignals(true);
  ui_->product_combo->clear();
  const ProductStore& store = bank_->products();
  for (int i = 0; i < static_cast<int>(store.size()); ++i) {
    const FinancialProduct& product = store[i];
    ui_->product_combo->addItem(
        QStringLiteral("№%1 · %2 · %3")
            .arg(product.id())
            .arg(ProductTypeTitle(product.TypeName()), ToQ(product.owner())),
        product.id());
  }
  const int index = ui_->product_combo->findData(current);
  ui_->product_combo->setCurrentIndex(index >= 0 ? index : 0);
  ui_->product_combo->blockSignals(false);
  UpdateProductInfo();
}

FinancialProduct* FilesWindow::SelectedProduct() const {
  if (ui_->product_combo->currentIndex() < 0) return nullptr;
  try {
    return &bank_->FindProduct(ui_->product_combo->currentData().toInt());
  } catch (const std::exception&) {
    return nullptr;
  }
}

// ЛР8 п.2: без продукту кнопки файлових операцій неактивні.
void FilesWindow::UpdateProductInfo() {
  const FinancialProduct* product = SelectedProduct();
  const bool has_product = product != nullptr;
  for (QPushButton* button :
       {ui_->save_button, ui_->load_button, ui_->service_button})
    button->setEnabled(has_product);
  ui_->product_hint->setText(
      has_product
          ? QStringLiteral("Клас %1, вартість %2/міс. Завантажити можна лише "
                           "файл продукту того самого класу.")
                .arg(ToQ(product->TypeName()), Money(product->MonthlyCost()))
          : QStringLiteral("Немає продуктів – створіть їх у вікні "
                           "«Продукти»."));
}

QString FilesWindow::AskSavePath(const QString& title) {
  const FinancialProduct* product = SelectedProduct();
  const QString suggested =
      QDir(last_dir_).filePath(QStringLiteral("product_%1_%2.txt")
                                   .arg(product->id())
                                   .arg(ToQ(product->TypeName())));
  const QString path =
      QFileDialog::getSaveFileName(this, title, suggested,
                                   QString::fromUtf8(kFilter));
  if (!path.isEmpty()) last_dir_ = QFileInfo(path).absolutePath();
  return path;
}

void FilesWindow::ShowFile(const QString& path) {
  ui_->file_path_label->setText(QDir::toNativeSeparators(path));
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    ui_->file_content_text->setPlainText(
        QStringLiteral("(файл не вдалося відкрити для перегляду)"));
    return;
  }
  ui_->file_content_text->setPlainText(QString::fromUtf8(file.readAll()));
}

void FilesWindow::Finish(bool ok, const QString& success_text) {
  ui_->result_label->show();
  ShowResult(ui_->result_label,
             ok ? success_text
                : QStringLiteral("FileError: ") + last_error_,
             ok);
}

// ЛР8 п.1: WriteProduct – запис полів продукту (віртуальний Write()).
void FilesWindow::SaveProduct() {
  FinancialProduct* product = SelectedProduct();
  if (product == nullptr) return;
  const QString path = AskSavePath(QStringLiteral("Зберегти продукт у файл"));
  if (path.isEmpty()) return;
  const bool ok = RunAction(
      QStringLiteral("Збереження продукту №%1 у файл").arg(product->id()),
      [&] { WriteProduct(*product, NativePath(path)); });
  if (ok) ShowFile(path);
  Finish(ok, QStringLiteral("Продукт №%1 збережено у файл «%2».")
                 .arg(product->id())
                 .arg(QFileInfo(path).fileName()));
}

// ЛР8 п.1: ReadProduct – читання полів у вибраний продукт (віртуальний
// Read()); інший тип у файлі, порожній чи відсутній файл – FileError.
void FilesWindow::LoadProduct() {
  FinancialProduct* product = SelectedProduct();
  if (product == nullptr) return;
  const QString path = QFileDialog::getOpenFileName(
      this, QStringLiteral("Завантажити продукт з файлу"), last_dir_,
      QString::fromUtf8(kFilter));
  if (path.isEmpty()) return;
  last_dir_ = QFileInfo(path).absolutePath();
  const bool ok = RunAction(
      QStringLiteral("Завантаження продукту №%1 з файлу").arg(product->id()),
      [&] { ReadProduct(*product, NativePath(path)); });
  ShowFile(path);
  Finish(ok, QStringLiteral("Поля продукту №%1 прочитано з файлу «%2».")
                 .arg(product->id())
                 .arg(QFileInfo(path).fileName()));
  UpdateProductInfo();
}

// ЛР8 п.1: Service – запис і повторне читання в межах однієї функції.
void FilesWindow::RunService() {
  FinancialProduct* product = SelectedProduct();
  if (product == nullptr) return;
  const QString path = AskSavePath(QStringLiteral("Service(): файл продукту"));
  if (path.isEmpty()) return;
  const bool ok = RunAction(
      QStringLiteral("Service() для продукту №%1").arg(product->id()),
      [&] { Service(*product, NativePath(path)); });
  if (ok) ShowFile(path);
  Finish(ok, QStringLiteral("Service(): продукт №%1 записано й прочитано "
                            "назад без втрат.")
                 .arg(product->id()));
}
