// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація діалогу створення клієнта.

#include "client_dialog.h"

#include <QStringList>

#include "qt_helpers.h"
#include "ui_client_dialog.h"

ClientDialog::ClientDialog(const std::string& account_number,
                           const std::string& card_number, QWidget* parent)
    : QDialog(parent), ui_(std::make_unique<Ui::ClientDialog>()) {
  ui_->setupUi(this);
  ui_->account_edit->setText(ToQ(account_number));
  ui_->card_number_edit->setText(ToQ(card_number));
  ui_->expiry_spin->setMinimum(kMinExpiryYear);

  connect(ui_->ok_button, &QPushButton::clicked, this, &QDialog::accept);
  connect(ui_->cancel_button, &QPushButton::clicked, this, &QDialog::reject);
  for (QLineEdit* edit : {ui_->first_name_edit, ui_->last_name_edit,
                          ui_->phone_edit, ui_->account_edit,
                          ui_->card_number_edit}) {
    connect(edit, &QLineEdit::textChanged, this,
            &ClientDialog::UpdateOkButton);
  }
  UpdateOkButton();
  ui_->first_name_edit->setFocus();
}

ClientDialog::~ClientDialog() = default;

BankSystem::ClientData ClientDialog::data() const {
  BankSystem::ClientData data;
  data.first_name = ToStd(ui_->first_name_edit->text().trimmed());
  data.last_name = ToStd(ui_->last_name_edit->text().trimmed());
  data.phone = ToStd(ui_->phone_edit->text());
  data.account_number = ToStd(ui_->account_edit->text().trimmed());
  data.account_balance = ui_->balance_spin->value();
  data.card_number = ToStd(ui_->card_number_edit->text());
  data.bank_name = ToStd(ui_->bank_combo->currentText().trimmed());
  data.card_type = ToStd(ui_->card_type_combo->currentText());
  data.expiry_year = ui_->expiry_spin->value();
  data.credit_limit = ui_->limit_spin->value();
  return data;
}

// ЛР8 п.2: запобігання помилкам – підказка, чого бракує, і неактивна «OK».
void ClientDialog::UpdateOkButton() {
  QStringList missing;
  if (ui_->first_name_edit->text().trimmed().isEmpty())
    missing << QStringLiteral("ім'я");
  if (ui_->last_name_edit->text().trimmed().isEmpty())
    missing << QStringLiteral("прізвище");
  if (!ui_->phone_edit->hasAcceptableInput())
    missing << QStringLiteral("телефон");
  if (ui_->account_edit->text().trimmed().isEmpty())
    missing << QStringLiteral("рахунок");
  if (!ui_->card_number_edit->hasAcceptableInput())
    missing << QStringLiteral("16 цифр картки");
  ui_->ok_button->setEnabled(missing.isEmpty());
  ui_->hint_label->setText(
      missing.isEmpty()
          ? QString()
          : QStringLiteral("Заповніть: ") + missing.join(QStringLiteral(", ")));
}
