// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація вікна «Аналітика платежів» (STL, ЛР7).

#include "analytics_window.h"

#include <algorithm>
#include <functional>
#include <iterator>
#include <numeric>
#include <queue>
#include <vector>

#include "bank_system.h"
#include "functors.h"
#include "qt_helpers.h"
#include "ui_analytics_window.h"

namespace {

enum Column { kDate, kSender, kType, kAmount, kFee };
enum SortMode { kByDate, kByAmountAsc, kByAmountDesc };

constexpr double kDefaultMax = 10000.0;
constexpr double kDefaultCommission = 1.5;
constexpr int kDefaultTop = 3;

}  // namespace

AnalyticsWindow::AnalyticsWindow(BankSystem* bank, QWidget* parent)
    : SectionWindow(bank, parent),
      ui_(std::make_unique<Ui::AnalyticsWindow>()) {
  ui_->setupUi(this);
  SetupTable(ui_->result_table, kSender);
  ui_->result_table->setSelectionMode(QAbstractItemView::SingleSelection);

  connect(ui_->apply_button, &QPushButton::clicked, this,
          [this] { Calculate(true); });
  connect(ui_->reset_button, &QPushButton::clicked, this,
          &AnalyticsWindow::ResetParameters);
  connect(ui_->close_button, &QPushButton::clicked, this, &QWidget::close);
  connect(ui_->min_spin, &QDoubleSpinBox::valueChanged, this,
          &AnalyticsWindow::ValidateRange);
  connect(ui_->max_spin, &QDoubleSpinBox::valueChanged, this,
          &AnalyticsWindow::ValidateRange);
  connect(ui_->range_check, &QCheckBox::toggled, this,
          &AnalyticsWindow::ValidateRange);

  Refresh();
}

AnalyticsWindow::~AnalyticsWindow() = default;

void AnalyticsWindow::Refresh() { Calculate(false); }

void AnalyticsWindow::ResetParameters() {
  ui_->sort_combo->setCurrentIndex(kByDate);
  ui_->min_spin->setValue(0.0);
  ui_->max_spin->setValue(kDefaultMax);
  ui_->range_check->setChecked(true);
  ui_->top_spin->setValue(kDefaultTop);
  ui_->commission_spin->setValue(kDefaultCommission);
  Calculate(false);
  emit statusMessage(QStringLiteral("Параметри аналітики скинуто"));
}

// ЛР8 п.2: запобігання помилкам – межі діапазону перевіряються одразу.
void AnalyticsWindow::ValidateRange() {
  const bool valid = !ui_->range_check->isChecked() ||
                     ui_->min_spin->value() <= ui_->max_spin->value();
  ui_->apply_button->setEnabled(valid);
  ui_->params_hint->setText(
      valid ? QStringLiteral("Дані беруться з History<PaymentRecord> і "
                             "копіюються у std::vector; оригінальна історія не "
                             "змінюється.")
            : QStringLiteral("Нижня межа більша за верхню – виправте "
                             "діапазон."));
}

// ЛР8 п.1: copy_if + AmountInRange, count_if, sort з компараторами,
// transform + CommissionCalculator, accumulate, priority_queue.
void AnalyticsWindow::Calculate(bool log_result) {
  const History<PaymentRecord>& history = bank_->payments();
  std::vector<PaymentRecord> all;
  for (int i = 0; i < static_cast<int>(history.Size()); ++i)
    all.push_back(history[i]);

  const AmountInRange in_range(ui_->min_spin->value(), ui_->max_spin->value());
  std::vector<PaymentRecord> selected;
  if (ui_->range_check->isChecked())
    std::copy_if(all.begin(), all.end(), std::back_inserter(selected),
                 in_range);
  else
    selected = all;
  const auto in_range_count = std::count_if(all.begin(), all.end(), in_range);

  switch (ui_->sort_combo->currentIndex()) {
    case kByAmountAsc:
      std::sort(selected.begin(), selected.end());
      break;
    case kByAmountDesc:
      std::sort(selected.begin(), selected.end(),
                std::greater<PaymentRecord>());
      break;
    default:
      std::sort(selected.begin(), selected.end(), EarlierDate());
      break;
  }

  const CommissionCalculator commission(ui_->commission_spin->value());
  std::vector<double> fees(selected.size());
  std::transform(selected.begin(), selected.end(), fees.begin(), commission);
  const double total = std::accumulate(
      selected.begin(), selected.end(), 0.0,
      [](double sum, const PaymentRecord& r) { return sum + r.amount(); });
  const double total_fee = std::accumulate(fees.begin(), fees.end(), 0.0);

  QTableWidget* table = ui_->result_table;
  table->setRowCount(0);
  for (int i = 0; i < static_cast<int>(selected.size()); ++i) {
    const PaymentRecord& record = selected[i];
    table->insertRow(i);
    table->setItem(i, kDate, TextItem(ToQ(record.date())));
    table->setItem(i, kSender, TextItem(ToQ(record.sender())));
    table->setItem(i, kType, TextItem(PaymentTypeName(record.type())));
    table->setItem(i, kAmount, MoneyItem(record.amount()));
    table->setItem(i, kFee, MoneyItem(fees[i]));
  }
  ui_->count_value->setText(
      QStringLiteral("%1 з %2").arg(in_range_count).arg(all.size()));
  ui_->sum_value->setText(Money(total));
  ui_->fee_value->setText(Money(total_fee));

  // priority_queue: на вершині завжди найбільший платіж (operator<).
  std::priority_queue<PaymentRecord> queue(selected.begin(), selected.end());
  ui_->top_list->clear();
  for (int place = 1; place <= ui_->top_spin->value() && !queue.empty();
       ++place) {
    const PaymentRecord& top = queue.top();
    ui_->top_list->addItem(QStringLiteral("%1. %2 – %3, %4")
                               .arg(place)
                               .arg(Money(top.amount()), ToQ(top.sender()),
                                    ToQ(top.date())));
    queue.pop();
  }

  if (!log_result) return;
  emit logMessage(
      QStringLiteral("Аналітика STL: %1 (%2)\n  copy_if → %3 записів, count_if "
                     "= %4, accumulate = %5, комісія transform = %6")
          .arg(ui_->sort_combo->currentText(),
               ui_->range_check->isChecked()
                   ? QStringLiteral("діапазон %1 – %2")
                         .arg(Money(ui_->min_spin->value()),
                              Money(ui_->max_spin->value()))
                   : QStringLiteral("усі платежі"))
          .arg(selected.size())
          .arg(in_range_count)
          .arg(Money(total), Money(total_fee)));
  emit statusMessage(
      QStringLiteral("Аналітику обчислено: %1 платежів").arg(selected.size()));
}
