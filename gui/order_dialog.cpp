// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація діалогу створення замовлення.

#include "order_dialog.h"

#include "qt_helpers.h"
#include "ui_order_dialog.h"

OrderDialog::OrderDialog(QWidget* parent)
    : QDialog(parent), ui_(std::make_unique<Ui::OrderDialog>()) {
  ui_->setupUi(this);
  connect(ui_->ok_button, &QPushButton::clicked, this, &QDialog::accept);
  connect(ui_->cancel_button, &QPushButton::clicked, this, &QDialog::reject);
  connect(ui_->description_edit, &QLineEdit::textChanged, this,
          &OrderDialog::UpdateOkButton);
  connect(ui_->amount_spin, &QDoubleSpinBox::valueChanged, this,
          &OrderDialog::UpdateOkButton);
  UpdateOkButton();
}

OrderDialog::~OrderDialog() = default;

std::string OrderDialog::description() const {
  return ToStd(ui_->description_edit->text().trimmed());
}

double OrderDialog::amount() const { return ui_->amount_spin->value(); }

// ЛР8 п.2: кнопка «Створити» неактивна, поки опис порожній або сума 0.
void OrderDialog::UpdateOkButton() {
  const bool has_text = !ui_->description_edit->text().trimmed().isEmpty();
  const bool has_amount = ui_->amount_spin->value() > 0.0;
  ui_->ok_button->setEnabled(has_text && has_amount);
  ui_->hint_label->setText(
      has_text ? (has_amount ? QString() : QStringLiteral("Вкажіть суму."))
               : QStringLiteral("Вкажіть опис замовлення."));
}
