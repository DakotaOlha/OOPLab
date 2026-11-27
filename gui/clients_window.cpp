// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація вікна «Клієнти та картки».

#include "clients_window.h"

#include <QKeySequence>
#include <QShortcut>

#include "amount_dialog.h"
#include "bank_system.h"
#include "client_dialog.h"
#include "qt_helpers.h"
#include "ui_clients_window.h"

namespace {

enum Column { kId, kName, kAccount, kCard, kBalance, kLimit, kExpiry, kState };

QString ClientName(const Client& client) {
  return ToQ(client.first_name_ + " " + client.last_name_);
}

QString CardTitle(const Client& client) {
  return ToQ(client.card().short_number()) + QStringLiteral(" клієнта ") +
         ClientName(client);
}

}  // namespace

ClientsWindow::ClientsWindow(BankSystem* bank, QWidget* parent)
    : SectionWindow(bank, parent), ui_(std::make_unique<Ui::ClientsWindow>()) {
  ui_->setupUi(this);
  SetupTable(ui_->clients_table, kCard);
  ui_->clients_table->setSelectionMode(QAbstractItemView::SingleSelection);
  ui_->commission_spin->setValue(Client::commission_percent());

  // ЛР8 п.1: сигнал → слот; тут слотами є звичайні методи вікна.
  connect(ui_->add_client_button, &QPushButton::clicked, this,
          &ClientsWindow::AddClient);
  connect(ui_->top_up_button, &QPushButton::clicked, this,
          &ClientsWindow::TopUp);
  connect(ui_->pay_button, &QPushButton::clicked, this, &ClientsWindow::Pay);
  connect(ui_->transfer_button, &QPushButton::clicked, this,
          &ClientsWindow::Transfer);
  connect(ui_->extend_button, &QPushButton::clicked, this,
          [this] { ChangeExpiry(true); });
  connect(ui_->shorten_button, &QPushButton::clicked, this,
          [this] { ChangeExpiry(false); });
  connect(ui_->limit_button, &QPushButton::clicked, this,
          &ClientsWindow::ChangeLimit);
  connect(ui_->block_button, &QPushButton::clicked, this,
          &ClientsWindow::ToggleBlock);
  connect(ui_->close_button, &QPushButton::clicked, this, &QWidget::close);
  connect(ui_->clients_table, &QTableWidget::itemSelectionChanged, this,
          &ClientsWindow::UpdateActions);
  connect(ui_->clients_table, &QTableWidget::cellDoubleClicked, this,
          &ClientsWindow::TopUp);
  connect(ui_->commission_spin, &QDoubleSpinBox::editingFinished, this, [this] {
    Client::set_commission_percent(ui_->commission_spin->value());
    emit statusMessage(
        QStringLiteral("Комісію за переказ з рахунку змінено: ") +
        ui_->commission_spin->text());
  });
  auto* new_shortcut = new QShortcut(QKeySequence::New, this);
  connect(new_shortcut, &QShortcut::activated, this, &ClientsWindow::AddClient);

  Refresh();
}

ClientsWindow::~ClientsWindow() = default;

void ClientsWindow::Refresh() {
  const Client* selected = SelectedClient();
  const int selected_id = selected != nullptr ? selected->client_id() : -1;

  QTableWidget* table = ui_->clients_table;
  table->setRowCount(0);
  for (const Client& client : bank_->clients()) {
    const CreditCard& card = client.card();
    const int row = table->rowCount();
    table->insertRow(row);
    table->setItem(row, kId, NumberItem(client.client_id()));
    QTableWidgetItem* name = TextItem(ClientName(client));
    name->setToolTip(ClientName(client) + QStringLiteral("\nТелефон: ") +
                     ToQ(client.phone_));
    table->setItem(row, kName, name);
    table->setItem(row, kAccount, MoneyItem(client.account_balance()));
    table->setItem(row, kCard,
                   TextItem(ToQ(card.card_type_ + " " + card.short_number())));
    table->setItem(row, kBalance, MoneyItem(card.balance()));
    table->setItem(row, kLimit, MoneyItem(card.credit_limit()));
    table->setItem(row, kExpiry, NumberItem(card.expiry_year_));
    table->setItem(row, kState, TextItem(card.is_blocked()
                                             ? QStringLiteral("Заблокована")
                                             : QStringLiteral("Активна")));
  }
  ui_->commission_spin->setValue(Client::commission_percent());
  if (selected_id >= 0) SelectClient(selected_id);
  UpdateActions();
}

Client* ClientsWindow::SelectedClient() const {
  const int row = SelectedRow(ui_->clients_table);
  if (row < 0) return nullptr;
  const int id =
      ui_->clients_table->item(row, kId)->data(Qt::DisplayRole).toInt();
  try {
    return &bank_->FindClient(id);
  } catch (const std::exception&) {
    return nullptr;
  }
}

void ClientsWindow::SelectClient(int client_id) {
  for (int row = 0; row < ui_->clients_table->rowCount(); ++row) {
    if (ui_->clients_table->item(row, kId)->data(Qt::DisplayRole).toInt() ==
        client_id) {
      ui_->clients_table->selectRow(row);
      return;
    }
  }
}

// ЛР8 п.2: без вибраного клієнта всі кнопки операцій неактивні.
void ClientsWindow::UpdateActions() {
  const Client* client = SelectedClient();
  const bool has_client = client != nullptr;
  for (QPushButton* button :
       {ui_->top_up_button, ui_->pay_button, ui_->transfer_button,
        ui_->extend_button, ui_->shorten_button, ui_->limit_button,
        ui_->block_button}) {
    button->setEnabled(has_client);
  }
  if (!has_client) {
    ui_->selected_label->setText(
        QStringLiteral("Нічого не вибрано. Клацніть рядок таблиці."));
    ui_->block_button->setText(QStringLiteral("Заблокувати"));
    return;
  }
  const CreditCard& card = client->card();
  ui_->transfer_button->setEnabled(bank_->clients().size() > 1);
  ui_->shorten_button->setEnabled(card.expiry_year_ > kMinExpiryYear);
  ui_->block_button->setText(card.is_blocked()
                                 ? QStringLiteral("Розблокувати")
                                 : QStringLiteral("Заблокувати"));
  ui_->selected_label->setText(
      QStringLiteral("<b>%1</b><br>%2<br>%3, %4 %5<br>Операцій з карткою: %6")
          .arg(ClientName(*client).toHtmlEscaped(), ToQ(client->phone_),
               ToQ(card.bank_name_), ToQ(card.card_type_),
               ToQ(card.short_number()))
          .arg(card.transaction_count()));
}

void ClientsWindow::AddClient() {
  ClientDialog dialog(bank_->NextAccountNumber(), bank_->NextCardNumber(),
                      this);
  if (dialog.exec() != QDialog::Accepted) return;
  const BankSystem::ClientData data = dialog.data();
  int new_id = -1;
  const QString title = QStringLiteral("Новий клієнт ") +
                        ToQ(data.first_name + " " + data.last_name);
  if (RunAction(title,
                [&] { new_id = bank_->AddClient(data).client_id(); })) {
    SelectClient(new_id);
  }
}

// ЛР8 п.1: CreditCard::operator+= – поповнення картки.
void ClientsWindow::TopUp() {
  Client* client = SelectedClient();
  if (client == nullptr) return;
  AmountDialog dialog(this);
  dialog.Configure(QStringLiteral("Поповнення картки"),
                   QStringLiteral("Зарахувати кошти на картку ") +
                       CardTitle(*client) + QStringLiteral(" (operator+=)."),
                   0.0, 1000000.0, 500.0, QStringLiteral(" грн"));
  if (dialog.exec() != QDialog::Accepted) return;
  const double amount = dialog.amount();
  RunAction(QStringLiteral("Поповнення картки ") +
                ToQ(client->card().short_number()) + QStringLiteral(" на ") +
                Money(amount),
            [&] { client->mutable_card() += amount; });
}

// ЛР8 п.1: CreditCard::operator-= – оплата з урахуванням ліміту.
void ClientsWindow::Pay() {
  Client* client = SelectedClient();
  if (client == nullptr) return;
  const CreditCard& card = client->card();
  AmountDialog dialog(this);
  dialog.Configure(
      QStringLiteral("Оплата карткою"),
      QStringLiteral("Списати кошти з картки ") + CardTitle(*client) +
          QStringLiteral(" (operator-=). Доступно з урахуванням ліміту: ") +
          Money(card.balance() + card.credit_limit()) + '.',
      0.0, 1000000.0, 250.0, QStringLiteral(" грн"));
  if (dialog.exec() != QDialog::Accepted) return;
  const double amount = dialog.amount();
  const int before = card.transaction_count();
  const QString title = QStringLiteral("Оплата карткою ") +
                        ToQ(card.short_number()) + QStringLiteral(" на ") +
                        Money(amount);
  if (RunAction(title, [&] { client->mutable_card() -= amount; }) &&
      card.transaction_count() == before) {
    ShowRefusal(title);
  }
}

// ЛР8 п.1: переказ з рахунку (Client::TransferToClient) або з картки
// (CreditCard::TransferTo); успішний переказ потрапляє в історію платежів.
void ClientsWindow::Transfer() {
  Client* sender = SelectedClient();
  if (sender == nullptr) return;
  QList<QPair<QString, int>> recipients;
  for (const Client& client : bank_->clients()) {
    if (client.client_id() != sender->client_id())
      recipients.append({ClientName(client), client.client_id()});
  }
  AmountDialog dialog(this);
  dialog.Configure(QStringLiteral("Переказ коштів"),
                   QStringLiteral("Відправник: ") + ClientName(*sender) + '.',
                   0.0, 1000000.0, 1000.0, QStringLiteral(" грн"));
  dialog.SetRecipients(recipients);
  dialog.SetModes({QStringLiteral("З рахунку, комісія %1 %")
                       .arg(Client::commission_percent()),
                   QStringLiteral("З картки, комісія %1 %")
                       .arg(kTransferCommissionPercent)});
  dialog.SetHint(QStringLiteral("Комісію сплачує відправник."));
  if (dialog.exec() != QDialog::Accepted) return;

  const double amount = dialog.amount();
  const bool from_card = dialog.mode() == 1;
  bool done = false;
  Client* receiver = nullptr;
  const QString title = QStringLiteral("Переказ ") + Money(amount) +
                        QStringLiteral(" від ") + ClientName(*sender);
  const bool no_exception = RunAction(title, [&] {
    receiver = &bank_->FindClient(dialog.recipient_id());
    done = from_card
               ? sender->mutable_card().TransferTo(receiver->mutable_card(),
                                                   amount)
               : sender->TransferToClient(*receiver, amount);
    if (done) {
      bank_->AddPaymentRecord(PaymentRecord(
          BankSystem::Today(), amount,
          from_card ? PaymentType::kCard : PaymentType::kAccount,
          ToStd(ClientName(*sender)), ToStd(ClientName(*receiver))));
    }
  });
  if (no_exception && !done) ShowRefusal(title);
}

// ЛР8 п.1: префіксні ++card / --card – строк дії картки ± 1 рік.
void ClientsWindow::ChangeExpiry(bool extend) {
  Client* client = SelectedClient();
  if (client == nullptr) return;
  CreditCard& card = client->mutable_card();
  const int before = card.expiry_year_;
  const QString title = (extend ? QStringLiteral("Продовження строку картки ")
                                : QStringLiteral("Скорочення строку картки ")) +
                        ToQ(card.short_number());
  if (RunAction(title,
                [&] {
                  if (extend)
                    ++card;
                  else
                    --card;
                }) &&
      card.expiry_year_ == before) {
    ShowRefusal(title);
  }
}

// ЛР8 п.1: CreditCard::operator*= – ліміт множиться на коефіцієнт.
void ClientsWindow::ChangeLimit() {
  Client* client = SelectedClient();
  if (client == nullptr) return;
  AmountDialog dialog(this);
  dialog.Configure(
      QStringLiteral("Зміна кредитного ліміту"),
      QStringLiteral("Поточний ліміт картки ") + CardTitle(*client) +
          QStringLiteral(": ") + Money(client->card().credit_limit()) +
          QStringLiteral(". Новий ліміт = ліміт × коефіцієнт (operator*=)."),
      0.0, 10.0, 1.5, QStringLiteral(" ×"));
  dialog.SetHint(QStringLiteral(
      "1,50 – збільшити на 50 %; 0,50 – зменшити вдвічі. Запит через "
      "адміністратора – у вікні «Адміністратор»."));
  if (dialog.exec() != QDialog::Accepted) return;
  const double factor = dialog.amount();
  RunAction(QStringLiteral("Зміна ліміту картки ") +
                ToQ(client->card().short_number()) +
                QStringLiteral(" × %1").arg(factor, 0, 'f', 2),
            [&] { client->mutable_card() *= factor; });
}

void ClientsWindow::ToggleBlock() {
  Client* client = SelectedClient();
  if (client == nullptr) return;
  CreditCard& card = client->mutable_card();
  if (card.is_blocked()) {
    RunAction(QStringLiteral("Розблокування картки ") +
                  ToQ(card.short_number()),
              [&] { card.Unblock(); });
    return;
  }
  const QString question =
      QStringLiteral("Заблокувати картку ") + CardTitle(*client) +
      QStringLiteral("? Оплати карткою стануть неможливими.");
  if (!ConfirmDanger(this, QStringLiteral("Блокування картки"), question,
                     QStringLiteral("Заблокувати"))) {
    return;
  }
  RunAction(QStringLiteral("Блокування картки ") + ToQ(card.short_number()),
            [&] { client->BlockCard(); });
}
