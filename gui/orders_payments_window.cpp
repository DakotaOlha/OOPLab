// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація вікна «Замовлення та платежі».

#include "orders_payments_window.h"

#include <cmath>
#include <set>

#include <QKeySequence>
#include <QShortcut>

#include "amount_dialog.h"
#include "bank_system.h"
#include "order_dialog.h"
#include "qt_helpers.h"
#include "ui_orders_payments_window.h"

namespace {

enum OrderColumn { kOrderId, kDescription, kAmount, kState };
enum PaymentColumn { kIndex, kDate, kSender, kReceiver, kType, kPaymentSum };

constexpr int kOrdersTab = 0;
constexpr int kHistoryTab = 1;

}  // namespace

OrdersPaymentsWindow::OrdersPaymentsWindow(BankSystem* bank, QWidget* parent)
    : SectionWindow(bank, parent),
      ui_(std::make_unique<Ui::OrdersPaymentsWindow>()) {
  ui_->setupUi(this);
  SetupTable(ui_->orders_table, kDescription);
  SetupTable(ui_->payments_table, kReceiver);
  ui_->payments_table->setSelectionMode(QAbstractItemView::SingleSelection);

  connect(ui_->new_order_button, &QPushButton::clicked, this,
          &OrdersPaymentsWindow::NewOrder);
  connect(ui_->combine_button, &QPushButton::clicked, this,
          &OrdersPaymentsWindow::CombineOrders);
  connect(ui_->discount_button, &QPushButton::clicked, this,
          &OrdersPaymentsWindow::DiscountOrder);
  connect(ui_->pay_button, &QPushButton::clicked, this,
          &OrdersPaymentsWindow::PayOrder);
  connect(ui_->search_button, &QPushButton::clicked, this,
          &OrdersPaymentsWindow::SearchPayment);
  connect(ui_->search_sender_edit, &QLineEdit::returnPressed, this,
          &OrdersPaymentsWindow::SearchPayment);
  connect(ui_->close_button, &QPushButton::clicked, this, &QWidget::close);
  connect(ui_->orders_table, &QTableWidget::itemSelectionChanged, this,
          &OrdersPaymentsWindow::UpdateActions);
  connect(ui_->orders_table, &QTableWidget::cellDoubleClicked, this,
          &OrdersPaymentsWindow::PayOrder);
  connect(ui_->payer_combo, &QComboBox::currentIndexChanged, this,
          &OrdersPaymentsWindow::UpdateActions);
  connect(ui_->sections_tabs, &QTabWidget::currentChanged, this,
          &OrdersPaymentsWindow::UpdateActions);
  connect(ui_->search_sender_edit, &QLineEdit::textChanged, this,
          &OrdersPaymentsWindow::UpdateActions);
  connect(ui_->search_amount_spin, &QDoubleSpinBox::valueChanged, this,
          &OrdersPaymentsWindow::UpdateActions);
  auto* new_shortcut = new QShortcut(QKeySequence::New, this);
  connect(new_shortcut, &QShortcut::activated, this,
          &OrdersPaymentsWindow::NewOrder);

  Refresh();
}

OrdersPaymentsWindow::~OrdersPaymentsWindow() = default;

void OrdersPaymentsWindow::Refresh() {
  RefreshOrders();
  RefreshPayers();
  RefreshHistory();
  UpdateActions();
}

void OrdersPaymentsWindow::ShowHistoryTab() {
  ui_->sections_tabs->setCurrentIndex(kHistoryTab);
}

void OrdersPaymentsWindow::RefreshOrders() {
  const QList<int> selected = SelectedOrderIds();
  QTableWidget* table = ui_->orders_table;
  table->setRowCount(0);
  for (const Order& order : bank_->orders()) {
    const int row = table->rowCount();
    table->insertRow(row);
    table->setItem(row, kOrderId, NumberItem(order.id()));
    table->setItem(row, kDescription, TextItem(ToQ(order.description())));
    table->setItem(row, kAmount, MoneyItem(order.amount()));
    table->setItem(row, kState,
                   TextItem(order.is_paid() ? QStringLiteral("Оплачено")
                                            : QStringLiteral("Очікує оплати")));
  }
  for (int id : selected) SelectOrder(id);
}

void OrdersPaymentsWindow::RefreshPayers() {
  const int current = ui_->payer_combo->currentData().toInt();
  ui_->payer_combo->blockSignals(true);
  ui_->payer_combo->clear();
  for (const Client& client : bank_->clients()) {
    ui_->payer_combo->addItem(ToQ(client.first_name_ + " " + client.last_name_),
                              client.client_id());
  }
  const int index = ui_->payer_combo->findData(current);
  ui_->payer_combo->setCurrentIndex(index >= 0 ? index : 0);
  ui_->payer_combo->blockSignals(false);
}

// ЛР8 п.1: History<PaymentRecord> – operator[], Total, Average, Max, Min.
void OrdersPaymentsWindow::RefreshHistory() {
  const History<PaymentRecord>& history = bank_->payments();
  QTableWidget* table = ui_->payments_table;
  table->setRowCount(0);
  for (int i = 0; i < static_cast<int>(history.Size()); ++i) {
    const PaymentRecord& record = history[i];
    table->insertRow(i);
    table->setItem(i, kIndex, NumberItem(i));
    table->setItem(i, kDate, TextItem(ToQ(record.date())));
    table->setItem(i, kSender, TextItem(ToQ(record.sender())));
    table->setItem(i, kReceiver, TextItem(ToQ(record.receiver())));
    table->setItem(i, kType, TextItem(PaymentTypeName(record.type())));
    table->setItem(i, kPaymentSum, MoneyItem(record.amount()));
  }
  if (history.IsEmpty()) {
    for (QLabel* label : {ui_->total_value, ui_->average_value,
                          ui_->max_value, ui_->min_value})
      label->setText(QStringLiteral("—"));
    return;
  }
  ui_->total_value->setText(Money(history.Total().amount()));
  ui_->average_value->setText(Money(history.Average().amount()));
  ui_->max_value->setText(Money(history.Max().amount()));
  ui_->min_value->setText(Money(history.Min().amount()));
  ui_->max_value->setToolTip(ToQ(history.Max().sender()));
  ui_->min_value->setToolTip(ToQ(history.Min().sender()));
}

QList<int> OrdersPaymentsWindow::SelectedOrderIds() const {
  std::set<int> rows;
  for (const QTableWidgetItem* item : ui_->orders_table->selectedItems())
    rows.insert(item->row());
  QList<int> ids;
  for (int row : rows) {
    ids.append(
        ui_->orders_table->item(row, kOrderId)->data(Qt::DisplayRole).toInt());
  }
  return ids;
}

void OrdersPaymentsWindow::SelectOrder(int order_id) {
  QTableWidget* table = ui_->orders_table;
  for (int row = 0; row < table->rowCount(); ++row) {
    if (table->item(row, kOrderId)->data(Qt::DisplayRole).toInt() == order_id) {
      table->setRangeSelected(
          QTableWidgetSelectionRange(row, 0, row, table->columnCount() - 1),
          true);
      return;
    }
  }
}

// ЛР8 п.2: кнопки активні лише тоді, коли дія має сенс для вибраного.
void OrdersPaymentsWindow::UpdateActions() {
  const QList<int> ids = SelectedOrderIds();
  int unpaid = 0;
  const Order* single = nullptr;
  for (const Order& order : bank_->orders()) {
    if (!ids.contains(order.id())) continue;
    if (!order.is_paid()) ++unpaid;
    single = &order;
  }
  if (single == nullptr && !ids.isEmpty()) return;
  const bool one_unpaid = ids.size() == 1 && unpaid == 1;
  ui_->combine_button->setEnabled(ids.size() == 2 && unpaid == 2);
  ui_->discount_button->setEnabled(one_unpaid);
  ui_->pay_button->setEnabled(
      one_unpaid && ui_->payer_combo->count() > 0 &&
      ui_->sections_tabs->currentIndex() == kOrdersTab);

  if (ids.isEmpty()) {
    ui_->order_summary_label->setText(
        QStringLiteral("Виберіть неоплачене замовлення в таблиці."));
  } else if (ids.size() == 1) {
    ui_->order_summary_label->setText(
        QStringLiteral("<b>#%1</b> %2<br>Сума: <b>%3</b><br>%4")
            .arg(single->id())
            .arg(ToQ(single->description()).toHtmlEscaped(),
                 Money(single->amount()),
                 single->is_paid() ? QStringLiteral("Вже оплачено.")
                                   : QStringLiteral("Очікує оплати.")));
  } else {
    ui_->order_summary_label->setText(
        QStringLiteral("Вибрано замовлень: %1. Для об'єднання потрібно рівно "
                       "два неоплачені.")
            .arg(ids.size()));
  }
  ui_->search_button->setEnabled(
      !ui_->search_sender_edit->text().trimmed().isEmpty() ||
      ui_->search_amount_spin->value() > 0.0);
}

void OrdersPaymentsWindow::NewOrder() {
  OrderDialog dialog(this);
  if (dialog.exec() != QDialog::Accepted) return;
  int new_id = -1;
  ui_->sections_tabs->setCurrentIndex(kOrdersTab);
  if (RunAction(QStringLiteral("Нове замовлення «") +
                    ToQ(dialog.description()) + QStringLiteral("»"),
                [&] {
                  new_id = bank_->AddOrder(dialog.description(),
                                           dialog.amount())
                               .id();
                })) {
    ui_->orders_table->clearSelection();
    SelectOrder(new_id);
  }
}

// ЛР8 п.1: Order::operator+ – об'єднання двох замовлень в одне.
void OrdersPaymentsWindow::CombineOrders() {
  const QList<int> ids = SelectedOrderIds();
  if (ids.size() != 2) return;
  int new_id = -1;
  if (RunAction(QStringLiteral("Об'єднання замовлень #%1 + #%2")
                    .arg(ids[0])
                    .arg(ids[1]),
                [&] { new_id = bank_->CombineOrders(ids[0], ids[1]).id(); })) {
    ui_->orders_table->clearSelection();
    SelectOrder(new_id);
  }
}

// ЛР8 п.1: Order::operator- – замовлення зі знижкою.
void OrdersPaymentsWindow::DiscountOrder() {
  const QList<int> ids = SelectedOrderIds();
  if (ids.size() != 1) return;
  const Order& order = bank_->FindOrder(ids[0]);
  AmountDialog dialog(this);
  dialog.Configure(QStringLiteral("Знижка на замовлення"),
                   QStringLiteral("Замовлення #%1 «%2» на %3. Нова сума = "
                                  "сума − знижка (operator-).")
                       .arg(order.id())
                       .arg(ToQ(order.description()), Money(order.amount())),
                   0.0, order.amount(), order.amount() * 0.1,
                   QStringLiteral(" грн"));
  if (dialog.exec() != QDialog::Accepted) return;
  const double discount = dialog.amount();
  RunAction(QStringLiteral("Знижка ") + Money(discount) +
                QStringLiteral(" на замовлення #%1").arg(ids[0]),
            [&] { bank_->DiscountOrder(ids[0], discount); });
}

// ЛР8 п.1: Payment::Execute – оплата замовлення карткою або з рахунку.
void OrdersPaymentsWindow::PayOrder() {
  const QList<int> ids = SelectedOrderIds();
  if (ids.size() != 1 || !ui_->pay_button->isEnabled()) return;
  const int order_id = ids[0];
  const int client_id = ui_->payer_combo->currentData().toInt();
  const PaymentType type = ui_->method_combo->currentIndex() == 0
                               ? PaymentType::kCard
                               : PaymentType::kAccount;
  const QString title = QStringLiteral("Оплата замовлення #%1 (%2, %3)")
                            .arg(order_id)
                            .arg(ui_->payer_combo->currentText(),
                                 PaymentTypeName(type).toLower());
  bool paid = false;
  if (!RunAction(title,
                 [&] { paid = bank_->PayOrder(order_id, client_id, type); }))
    return;
  if (!paid) {
    ShowRefusal(title);
    return;
  }
  ShowInfo(
      this, QStringLiteral("Оплату виконано"),
      QStringLiteral("Замовлення #%1 оплачено. Запис додано в історію "
                     "платежів.")
          .arg(order_id));
}

// ЛР8 п.1: History::IndexOf / Contains – пошук запису в історії.
void OrdersPaymentsWindow::SearchPayment() {
  const QString sender = ui_->search_sender_edit->text().trimmed();
  const double amount = ui_->search_amount_spin->value();
  const History<PaymentRecord>& history = bank_->payments();
  int found = -1;
  for (int i = 0; i < static_cast<int>(history.Size()) && found < 0; ++i) {
    const PaymentRecord& record = history[i];
    const bool sender_ok =
        sender.isEmpty() ||
        ToQ(record.sender()).contains(sender, Qt::CaseInsensitive);
    const bool amount_ok =
        amount <= 0.0 || std::fabs(record.amount() - amount) < 0.005;
    if (sender_ok && amount_ok && history.Contains(record))
      found = history.IndexOf(record);
  }
  if (found < 0) {
    ui_->payments_table->clearSelection();
    ui_->search_result_label->setText(QStringLiteral("Платіж не знайдено."));
    emit statusMessage(QStringLiteral("Пошук платежу: нічого не знайдено"));
    return;
  }
  ui_->payments_table->selectRow(found);
  ui_->payments_table->scrollToItem(ui_->payments_table->item(found, 0));
  ui_->search_result_label->setText(
      QStringLiteral("Знайдено: IndexOf = %1").arg(found));
  emit statusMessage(QStringLiteral("Пошук платежу: запис #%1").arg(found));
}
