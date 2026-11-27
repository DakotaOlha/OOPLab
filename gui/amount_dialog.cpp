// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація діалогу введення суми.

#include "amount_dialog.h"

#include "ui_amount_dialog.h"

AmountDialog::AmountDialog(QWidget* parent)
    : QDialog(parent), ui_(std::make_unique<Ui::AmountDialog>()) {
  ui_->setupUi(this);
  ui_->amount_form->setRowVisible(ui_->recipient_combo, false);
  ui_->amount_form->setRowVisible(ui_->mode_combo, false);
  ui_->hint_label->hide();
  // ЛР8 п.1: сигнал clicked кнопки з'єднано зі слотом accept/reject діалогу.
  connect(ui_->ok_button, &QPushButton::clicked, this, &QDialog::accept);
  connect(ui_->cancel_button, &QPushButton::clicked, this, &QDialog::reject);
  connect(ui_->amount_spin, &QDoubleSpinBox::valueChanged, this,
          &AmountDialog::UpdateOkButton);
  ui_->amount_spin->selectAll();
}

AmountDialog::~AmountDialog() = default;

void AmountDialog::Configure(const QString& title, const QString& prompt,
                             double minimum, double maximum, double value,
                             const QString& suffix) {
  setWindowTitle(title);
  ui_->title_label->setText(title);
  ui_->prompt_label->setText(prompt);
  ui_->amount_spin->setRange(minimum, maximum);
  ui_->amount_spin->setSuffix(suffix);
  ui_->amount_spin->setValue(value);
  ui_->amount_spin->selectAll();
  UpdateOkButton();
}

void AmountDialog::SetRecipients(
    const QList<QPair<QString, int>>& recipients) {
  ui_->recipient_combo->clear();
  for (const auto& [name, id] : recipients)
    ui_->recipient_combo->addItem(name, id);
  ui_->amount_form->setRowVisible(ui_->recipient_combo, true);
  UpdateOkButton();
}

void AmountDialog::SetModes(const QStringList& modes) {
  ui_->mode_combo->clear();
  ui_->mode_combo->addItems(modes);
  ui_->amount_form->setRowVisible(ui_->mode_combo, true);
}

void AmountDialog::SetHint(const QString& hint) {
  ui_->hint_label->setText(hint);
  ui_->hint_label->setVisible(!hint.isEmpty());
}

double AmountDialog::amount() const { return ui_->amount_spin->value(); }

int AmountDialog::recipient_id() const {
  return ui_->recipient_combo->currentData().toInt();
}

int AmountDialog::mode() const { return ui_->mode_combo->currentIndex(); }

// ЛР8 п.2: запобігання помилкам – нульова сума або відсутній отримувач.
void AmountDialog::UpdateOkButton() {
  const bool needs_recipient = ui_->recipient_combo->isVisibleTo(this);
  ui_->ok_button->setEnabled(
      ui_->amount_spin->value() > 0.0 &&
      (!needs_recipient || ui_->recipient_combo->count() > 0));
}
