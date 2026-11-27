// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація діалогу створення фінансового продукту.

#include "product_dialog.h"

#include <string>

#include <QStringList>

#include "credit_account.h"
#include "current_account.h"
#include "installment_plan.h"
#include "insurance.h"
#include "loyalty_program.h"
#include "premium_account.h"
#include "qt_helpers.h"
#include "savings_account.h"
#include "ui_product_dialog.h"

namespace {

// Порядок збігається зі сторінками type_pages у product_dialog.ui.
enum ProductKind {
  kCurrent,
  kSavings,
  kCredit,
  kInstallment,
  kInsurance,
  kLoyalty,
  kPremium
};

constexpr const char* kTypeNames[] = {
    "CurrentAccount", "SavingsAccount", "CreditAccount", "InstallmentPlan",
    "Insurance",      "LoyaltyProgram", "PremiumAccount"};

constexpr char kCurrency[] = "грн";

bool HasAccount(int kind) {
  return kind != kInsurance && kind != kLoyalty;
}

}  // namespace

ProductDialog::ProductDialog(QWidget* parent)
    : QDialog(parent), ui_(std::make_unique<Ui::ProductDialog>()) {
  ui_->setupUi(this);
  for (const char* type_name : kTypeNames)
    ui_->type_combo->addItem(ProductTypeTitle(type_name), type_name);

  connect(ui_->ok_button, &QPushButton::clicked, this, &QDialog::accept);
  connect(ui_->cancel_button, &QPushButton::clicked, this, &QDialog::reject);
  connect(ui_->type_combo, &QComboBox::currentIndexChanged, this,
          &ProductDialog::OnTypeChanged);
  for (QLineEdit* edit :
       {ui_->owner_edit, ui_->account_edit, ui_->current_card_edit,
        ui_->installment_purchase_edit, ui_->insurance_policy_edit,
        ui_->insurance_insurer_edit, ui_->loyalty_program_edit,
        ui_->premium_card_edit, ui_->premium_policy_edit,
        ui_->premium_program_edit}) {
    connect(edit, &QLineEdit::textChanged, this,
            &ProductDialog::UpdateOkButton);
  }
  OnTypeChanged(0);
  ui_->owner_edit->setFocus();
}

ProductDialog::~ProductDialog() = default;

void ProductDialog::OnTypeChanged(int index) {
  ui_->type_pages->setCurrentIndex(index);
  ui_->account_group->setVisible(HasAccount(index));
  // PremiumAccount завжди відкривається в ПриватБанку (константа класу).
  ui_->bank_combo->setEnabled(index != kPremium);
  if (index == kPremium) ui_->bank_combo->setCurrentText("ПриватБанк");
  ui_->details_group->setTitle(QStringLiteral("Параметри: ") +
                               ui_->type_combo->currentText());
  UpdateOkButton();
}

// ЛР8 п.2: кожен тип має свої обов'язкові поля – перевірка до створення.
void ProductDialog::UpdateOkButton() {
  const int kind = ui_->type_combo->currentIndex();
  QStringList missing;
  if (ui_->owner_edit->text().trimmed().isEmpty())
    missing << QStringLiteral("власник");
  if (HasAccount(kind) && ui_->account_edit->text().trimmed().isEmpty())
    missing << QStringLiteral("номер рахунку");
  switch (kind) {
    case kCurrent:
      if (!ui_->current_card_edit->hasAcceptableInput())
        missing << QStringLiteral("16 цифр картки");
      break;
    case kInstallment:
      if (ui_->installment_purchase_edit->text().trimmed().isEmpty())
        missing << QStringLiteral("покупка");
      break;
    case kInsurance:
      if (ui_->insurance_policy_edit->text().trimmed().isEmpty())
        missing << QStringLiteral("номер поліса");
      if (ui_->insurance_insurer_edit->text().trimmed().isEmpty())
        missing << QStringLiteral("страховик");
      break;
    case kLoyalty:
      if (ui_->loyalty_program_edit->text().trimmed().isEmpty())
        missing << QStringLiteral("назва програми");
      break;
    case kPremium:
      if (!ui_->premium_card_edit->hasAcceptableInput())
        missing << QStringLiteral("16 цифр картки");
      if (ui_->premium_policy_edit->text().trimmed().isEmpty())
        missing << QStringLiteral("номер поліса");
      if (ui_->premium_program_edit->text().trimmed().isEmpty())
        missing << QStringLiteral("програма лояльності");
      break;
    default:
      break;
  }
  ui_->ok_button->setEnabled(missing.isEmpty());
  ui_->hint_label->setText(
      missing.isEmpty()
          ? QString()
          : QStringLiteral("Заповніть: ") + missing.join(QStringLiteral(", ")));
}

FinancialProduct* ProductDialog::CreateProduct() const {
  const std::string owner = ToStd(ui_->owner_edit->text().trimmed());
  const int year = ui_->year_spin->value();
  const std::string bank = ToStd(ui_->bank_combo->currentText().trimmed());
  const std::string account = ToStd(ui_->account_edit->text().trimmed());
  const double balance = ui_->balance_spin->value();

  switch (ui_->type_combo->currentIndex()) {
    case kCurrent:
      return new CurrentAccount(
          owner, bank, kCurrency, account, balance, year,
          ToStd(ui_->current_card_edit->text()),
          ui_->current_overdraft_spin->value(), ui_->current_fee_spin->value(),
          ui_->current_daily_spin->value());
    case kSavings:
      return new SavingsAccount(owner, bank, kCurrency, account, balance, year,
                                ui_->savings_rate_spin->value(),
                                ui_->savings_term_spin->value(),
                                ui_->savings_min_spin->value());
    case kCredit:
      return new CreditAccount(owner, bank, kCurrency, account, balance, year,
                               ui_->credit_limit_spin->value(),
                               ui_->credit_rate_spin->value(),
                               ui_->credit_overdue_spin->value());
    case kInstallment:
      return new InstallmentPlan(
          owner, bank, account, balance, year,
          ui_->installment_overdraft_spin->value(),
          ToStd(ui_->installment_purchase_edit->text().trimmed()),
          ui_->installment_total_spin->value(),
          ui_->installment_parts_spin->value(),
          ui_->installment_month_spin->value());
    case kInsurance:
      return new Insurance(
          owner, year, ToStd(ui_->insurance_policy_edit->text().trimmed()),
          ToStd(ui_->insurance_insurer_edit->text().trimmed()),
          ui_->insurance_coverage_spin->value(),
          ui_->insurance_rate_spin->value(), ui_->insurance_term_spin->value());
    case kLoyalty:
      return new LoyaltyProgram(
          owner, ToStd(ui_->loyalty_program_edit->text().trimmed()),
          ToStd(ui_->loyalty_level_combo->currentText()),
          ui_->loyalty_cashback_spin->value(),
          ui_->loyalty_points_spin->value(), year);
    case kPremium:
      return new PremiumAccount(
          owner, account, balance, year, ToStd(ui_->premium_card_edit->text()),
          ui_->premium_overdraft_spin->value(),
          ToStd(ui_->premium_policy_edit->text().trimmed()),
          ui_->premium_coverage_spin->value(),
          ToStd(ui_->premium_program_edit->text().trimmed()),
          ui_->premium_cashback_spin->value(), year);
    default:
      return nullptr;
  }
}
