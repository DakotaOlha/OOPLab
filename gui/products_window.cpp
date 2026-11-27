// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація вікна «Фінансові продукти».

#include "products_window.h"

#include <QKeySequence>
#include <QShortcut>

#include "bank_system.h"
#include "cout_capture.h"
#include "financial_product.h"
#include "product_dialog.h"
#include "qt_helpers.h"
#include "ui_products_window.h"

namespace {

enum Column { kId, kType, kOwner, kYear, kCost };

}  // namespace

ProductsWindow::ProductsWindow(BankSystem* bank, QWidget* parent)
    : SectionWindow(bank, parent),
      ui_(std::make_unique<Ui::ProductsWindow>()) {
  ui_->setupUi(this);
  SetupTable(ui_->products_table, kOwner);
  ui_->products_table->setSelectionMode(QAbstractItemView::SingleSelection);

  connect(ui_->add_product_button, &QPushButton::clicked, this,
          &ProductsWindow::AddProduct);
  connect(ui_->delete_button, &QPushButton::clicked, this,
          &ProductsWindow::DeleteSelected);
  connect(ui_->remove_expensive_button, &QPushButton::clicked, this,
          &ProductsWindow::RemoveExpensive);
  connect(ui_->show_all_button, &QPushButton::clicked, this,
          &ProductsWindow::ShowAll);
  connect(ui_->close_button, &QPushButton::clicked, this, &QWidget::close);
  connect(ui_->products_table, &QTableWidget::itemSelectionChanged, this,
          &ProductsWindow::UpdateActions);
  auto* new_shortcut = new QShortcut(QKeySequence::New, this);
  connect(new_shortcut, &QShortcut::activated, this,
          &ProductsWindow::AddProduct);
  auto* delete_shortcut = new QShortcut(QKeySequence::Delete,
                                        ui_->products_table);
  connect(delete_shortcut, &QShortcut::activated, this,
          &ProductsWindow::DeleteSelected);

  Refresh();
}

ProductsWindow::~ProductsWindow() = default;

// ЛР8 п.1: поліморфізм – TypeName() і MonthlyCost() викликаються через
// посилання на FinancialProduct, а виконується версія конкретного класу.
void ProductsWindow::Refresh() {
  const FinancialProduct* selected = SelectedProduct();
  const int selected_id = selected != nullptr ? selected->id() : -1;

  const ProductStore& store = bank_->products();
  QTableWidget* table = ui_->products_table;
  table->setRowCount(0);
  for (int i = 0; i < static_cast<int>(store.size()); ++i) {
    const FinancialProduct& product = store[i];
    table->insertRow(i);
    table->setItem(i, kId, NumberItem(product.id()));
    QTableWidgetItem* type = TextItem(ProductTypeTitle(product.TypeName()));
    type->setToolTip(QStringLiteral("Клас: ") + ToQ(product.TypeName()));
    table->setItem(i, kType, type);
    table->setItem(i, kOwner, TextItem(ToQ(product.owner())));
    table->setItem(i, kYear, NumberItem(product.start_year()));
    table->setItem(i, kCost, MoneyItem(product.MonthlyCost()));
  }
  ui_->capacity_label->setText(
      QStringLiteral("У масиві: %1 з %2 · створено за весь час: %3 · живих: %4")
          .arg(store.size())
          .arg(BankSystem::kProductCapacity)
          .arg(FinancialProduct::created_count())
          .arg(FinancialProduct::alive_count()));
  ui_->remove_expensive_button->setEnabled(store.size() > 0);
  if (selected_id >= 0) SelectProduct(selected_id);
  UpdateActions();
}

FinancialProduct* ProductsWindow::SelectedProduct() const {
  const int row = SelectedRow(ui_->products_table);
  if (row < 0) return nullptr;
  const int id =
      ui_->products_table->item(row, kId)->data(Qt::DisplayRole).toInt();
  try {
    return &bank_->FindProduct(id);
  } catch (const std::exception&) {
    return nullptr;
  }
}

void ProductsWindow::SelectProduct(int product_id) {
  for (int row = 0; row < ui_->products_table->rowCount(); ++row) {
    if (ui_->products_table->item(row, kId)->data(Qt::DisplayRole).toInt() ==
        product_id) {
      ui_->products_table->selectRow(row);
      return;
    }
  }
}

void ProductsWindow::UpdateActions() {
  const FinancialProduct* product = SelectedProduct();
  ui_->delete_button->setEnabled(product != nullptr);
  if (product == nullptr) {
    ui_->describe_text->clear();
    return;
  }
  // Describe() лише друкує – перехоплюємо cout без запису в журнал.
  CoutCapture capture;
  product->Describe();
  ui_->describe_text->setPlainText(ToQ(capture.Text()));
}

void ProductsWindow::AddProduct() {
  ProductDialog dialog(this);
  if (dialog.exec() != QDialog::Accepted) return;
  int new_id = -1;
  if (RunAction(QStringLiteral("Створення продукту"), [&] {
        FinancialProduct* product = dialog.CreateProduct();
        new_id = product->id();
        bank_->AddProduct(product);
      })) {
    SelectProduct(new_id);
  }
}

// ЛР8 п.2: підтвердження перед видаленням; деструктори видно в журналі.
void ProductsWindow::DeleteSelected() {
  const FinancialProduct* product = SelectedProduct();
  if (product == nullptr) return;
  const int id = product->id();
  const QString name = ProductTypeTitle(product->TypeName()) +
                       QStringLiteral(" №%1 (%2)").arg(id).arg(
                           ToQ(product->owner()));
  if (!ConfirmDanger(this, QStringLiteral("Видалення продукту"),
                     QStringLiteral("Видалити продукт ") + name +
                         QStringLiteral("? Дію не можна скасувати."),
                     QStringLiteral("Видалити"))) {
    return;
  }
  RunAction(QStringLiteral("Видалення продукту ") + name,
            [&] { bank_->products().RemoveDynamicById(id); });
}

// ЛР8 п.1: ProductStore::Service_Dinamic; якщо жоден продукт не дорожчий
// за поріг, клас кидає NotFoundError – його покаже RunAction.
void ProductsWindow::RemoveExpensive() {
  const double threshold = ui_->threshold_spin->value();
  const int count = bank_->products().CountIf(
      [threshold](const FinancialProduct& p) {
        return p.MonthlyCost() > threshold;
      });
  if (count > 0 &&
      !ConfirmDanger(this, QStringLiteral("Видалення за порогом"),
                     QStringLiteral("Буде видалено продуктів: %1 (вартість "
                                    "понад %2/міс.). Продовжити?")
                         .arg(count)
                         .arg(Money(threshold)),
                     QStringLiteral("Видалити"))) {
    return;
  }
  int removed = 0;
  if (RunAction(QStringLiteral("Видалення продуктів дорожчих за ") +
                    Money(threshold),
                [&] {
                  removed = bank_->products().Service_Dinamic(threshold);
                })) {
    emit statusMessage(QStringLiteral("Видалено продуктів: %1").arg(removed));
  }
}

void ProductsWindow::ShowAll() {
  RunAction(QStringLiteral("FinancialProduct::ShowAll()"),
            [] { FinancialProduct::ShowAll(); });
  ui_->products_table->clearSelection();
  ui_->describe_text->setPlainText(last_output_);
}
