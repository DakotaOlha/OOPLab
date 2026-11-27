// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація вікна «Адміністратор».

#include "administrator_window.h"

#include "bank_system.h"
#include "qt_helpers.h"
#include "ui_administrator_window.h"

namespace {

enum Column { kClient, kCard, kBalance, kLimit, kState };

// Умова Administrator::ReviewLimitRequest: на рахунку ≥ 20 % нового ліміту.
constexpr double kRequiredShare = 0.2;

QString ClientName(const Client& client) {
  return ToQ(client.first_name_ + " " + client.last_name_);
}

}  // namespace

AdministratorWindow::AdministratorWindow(BankSystem* bank, QWidget* parent)
    : SectionWindow(bank, parent),
      ui_(std::make_unique<Ui::AdministratorWindow>()) {
  ui_->setupUi(this);
  SetupTable(ui_->cards_table, kClient);
  ui_->cards_table->setSelectionMode(QAbstractItemView::NoSelection);
  ui_->title_label->setText(QStringLiteral("Адміністратор: ") +
                            ToQ(bank_->administrator_name()));
  ui_->result_label->hide();

  connect(ui_->submit_request_button, &QPushButton::clicked, this,
          &AdministratorWindow::SubmitRequest);
  connect(ui_->check_cards_button, &QPushButton::clicked, this,
          &AdministratorWindow::CheckAllCards);
  connect(ui_->close_button, &QPushButton::clicked, this, &QWidget::close);
  connect(ui_->client_combo, &QComboBox::currentIndexChanged, this, [this] {
    ui_->result_label->hide();
    ShowClientDetails();
    if (const Client* client = SelectedClient())
      ui_->new_limit_spin->setValue(client->card().credit_limit() * 1.5);
  });

  Refresh();
  if (const Client* client = SelectedClient())
    ui_->new_limit_spin->setValue(client->card().credit_limit() * 1.5);
}

AdministratorWindow::~AdministratorWindow() = default;

void AdministratorWindow::Refresh() {
  const int current = ui_->client_combo->currentData().toInt();
  ui_->client_combo->blockSignals(true);
  ui_->client_combo->clear();
  QTableWidget* table = ui_->cards_table;
  table->setRowCount(0);
  for (const Client& client : bank_->clients()) {
    ui_->client_combo->addItem(ClientName(client), client.client_id());
    const CreditCard& card = client.card();
    const int row = table->rowCount();
    table->insertRow(row);
    table->setItem(row, kClient, TextItem(ClientName(client)));
    table->setItem(row, kCard, TextItem(ToQ(card.short_number())));
    table->setItem(row, kBalance, MoneyItem(card.balance()));
    table->setItem(row, kLimit, MoneyItem(card.credit_limit()));
    table->setItem(row, kState, TextItem(card.is_blocked()
                                             ? QStringLiteral("Заблокована")
                                             : QStringLiteral("Активна")));
  }
  const int index = ui_->client_combo->findData(current);
  ui_->client_combo->setCurrentIndex(index >= 0 ? index : 0);
  ui_->client_combo->blockSignals(false);
  ui_->submit_request_button->setEnabled(ui_->client_combo->count() > 0);
  ui_->check_cards_button->setEnabled(ui_->client_combo->count() > 0);
  ShowClientDetails();
}

Client* AdministratorWindow::SelectedClient() const {
  if (ui_->client_combo->currentIndex() < 0) return nullptr;
  try {
    return &bank_->FindClient(ui_->client_combo->currentData().toInt());
  } catch (const std::exception&) {
    return nullptr;
  }
}

void AdministratorWindow::ShowClientDetails() {
  const Client* client = SelectedClient();
  if (client == nullptr) {
    for (QLabel* label : {ui_->current_limit_value, ui_->account_value,
                          ui_->card_state_value})
      label->setText(QStringLiteral("—"));
    return;
  }
  ui_->current_limit_value->setText(Money(client->card().credit_limit()));
  ui_->account_value->setText(Money(client->account_balance()));
  ui_->card_state_value->setText(
      ToQ(client->card().short_number()) +
      (client->card().is_blocked() ? QStringLiteral(" · заблокована")
                                   : QStringLiteral(" · активна")));
}

// ЛР8 п.1: Administrator::ReviewLimitRequest; пояснення рішення будується
// з тих самих умов, що й у класі ЛР3.
void AdministratorWindow::SubmitRequest() {
  Client* client = SelectedClient();
  if (client == nullptr) return;
  const double new_limit = ui_->new_limit_spin->value();
  const double old_limit = client->card().credit_limit();
  const double account = client->account_balance();
  const bool blocked = client->card().is_blocked();

  bool approved = false;
  if (!RunAction(QStringLiteral("Запит на ліміт ") + Money(new_limit) +
                     QStringLiteral(" для ") + ClientName(*client),
                 [&] {
                   approved = bank_->administrator().ReviewLimitRequest(
                       client, new_limit);
                 })) {
    return;
  }
  QString reason;
  if (approved && new_limit <= old_limit) {
    reason = QStringLiteral("ЗАТВЕРДЖЕНО. Новий ліміт %1 не перевищує "
                            "поточний %2.")
                 .arg(Money(new_limit), Money(old_limit));
  } else if (approved) {
    reason = QStringLiteral("ЗАТВЕРДЖЕНО. Картка активна, на рахунку %1 – це "
                            "не менше 20 % нового ліміту (%2).")
                 .arg(Money(account), Money(new_limit * kRequiredShare));
  } else if (blocked) {
    reason = QStringLiteral("ВІДХИЛЕНО. Картку заблоковано – збільшити ліміт "
                            "неможливо.");
  } else {
    reason = QStringLiteral("ВІДХИЛЕНО. На рахунку %1, а потрібно щонайменше "
                            "%2 (20 % нового ліміту).")
                 .arg(Money(account), Money(new_limit * kRequiredShare));
  }
  ui_->result_label->show();
  ShowResult(ui_->result_label, reason, approved);
  emit statusMessage(approved ? QStringLiteral("Запит на ліміт затверджено")
                              : QStringLiteral("Запит на ліміт відхилено"));
}

void AdministratorWindow::CheckAllCards() {
  int blocked_before = 0;
  for (const Client& client : bank_->clients())
    blocked_before += client.card().is_blocked() ? 1 : 0;
  if (!RunAction(QStringLiteral("Перевірка всіх карток"),
                 [this] { bank_->administrator().CheckAllCards(); })) {
    return;
  }
  int blocked_after = 0;
  for (const Client& client : bank_->clients())
    blocked_after += client.card().is_blocked() ? 1 : 0;
  const int newly_blocked = blocked_after - blocked_before;
  ui_->result_label->show();
  ShowResult(ui_->result_label,
             newly_blocked == 0
                 ? QStringLiteral("Перевірено карток: %1. Перевищення кредиту "
                                  "немає.")
                       .arg(bank_->clients().size())
                 : QStringLiteral("Перевірено карток: %1. Заблоковано за "
                                  "перевищення кредиту: %2.")
                       .arg(bank_->clients().size())
                       .arg(newly_blocked),
             newly_blocked == 0);
}
