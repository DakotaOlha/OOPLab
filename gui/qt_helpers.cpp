// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація допоміжних функцій інтерфейсу.

#include "qt_helpers.h"

#include <map>

#include <QPushButton>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QTableWidget>

#include "exceptions.h"

namespace {

// Відступ клітинки з theme.qss (padding: 0 8px) Qt не враховує в ширині
// колонки ResizeToContents – делегат додає його, щоб текст не обрізався.
class PaddedDelegate : public QStyledItemDelegate {
 public:
  using QStyledItemDelegate::QStyledItemDelegate;

  QSize sizeHint(const QStyleOptionViewItem& option,
                 const QModelIndex& index) const override {
    return QStyledItemDelegate::sizeHint(option, index) + QSize(kPadding, 0);
  }

 private:
  static constexpr int kPadding = 2 * 8 + 4;
};

}  // namespace

QString Money(double amount) {
  static const QLocale kLocale(QLocale::Ukrainian, QLocale::Ukraine);
  return kLocale.toString(amount, 'f', 2) + QStringLiteral(" грн");
}

QString PaymentTypeName(PaymentType type) {
  return type == PaymentType::kCard ? QStringLiteral("Картка")
                                    : QStringLiteral("Рахунок");
}

QString ProductTypeTitle(const std::string& type_name) {
  static const std::map<std::string, QString> kTitles = {
      {"CurrentAccount", QStringLiteral("Поточний рахунок")},
      {"SavingsAccount", QStringLiteral("Депозит")},
      {"CreditAccount", QStringLiteral("Кредитний рахунок")},
      {"InstallmentPlan", QStringLiteral("Розстрочка")},
      {"Insurance", QStringLiteral("Страховка")},
      {"LoyaltyProgram", QStringLiteral("Програма лояльності")},
      {"PremiumAccount", QStringLiteral("Преміум-рахунок")},
  };
  const auto it = kTitles.find(type_name);
  return it == kTitles.end() ? ToQ(type_name) : it->second;
}

QTableWidgetItem* TextItem(const QString& text) {
  auto* item = new QTableWidgetItem(text);
  item->setToolTip(text);
  return item;
}

QTableWidgetItem* MoneyItem(double amount) {
  auto* item = new QTableWidgetItem;
  item->setData(Qt::DisplayRole, Money(amount).chopped(4));
  item->setData(Qt::UserRole, amount);
  item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
  return item;
}

QTableWidgetItem* NumberItem(int value) {
  auto* item = new QTableWidgetItem;
  item->setData(Qt::DisplayRole, value);
  item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
  return item;
}

void SetupTable(QTableWidget* table, int stretch_column) {
  QHeaderView* header = table->horizontalHeader();
  header->setSectionResizeMode(QHeaderView::ResizeToContents);
  if (stretch_column >= 0)
    header->setSectionResizeMode(stretch_column, QHeaderView::Stretch);
  header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
  header->setHighlightSections(false);
  table->setItemDelegate(new PaddedDelegate(table));
  table->verticalHeader()->setVisible(false);
  table->verticalHeader()->setDefaultSectionSize(34);
  table->setSelectionBehavior(QAbstractItemView::SelectRows);
}

int SelectedRow(const QTableWidget* table) {
  const QList<QTableWidgetItem*> items = table->selectedItems();
  return items.isEmpty() ? -1 : items.first()->row();
}

void SetStyleProperty(QWidget* widget, const char* name,
                      const QString& value) {
  widget->setProperty(name, value);
  widget->style()->unpolish(widget);
  widget->style()->polish(widget);
}

void ShowResult(QLabel* label, const QString& text, bool success) {
  label->setText(text);
  SetStyleProperty(label, "state",
                   success ? QStringLiteral("success")
                           : QStringLiteral("error"));
}

// ЛР8 п.2: тип винятку ЛР5 перекладається на зрозумілий заголовок.
void ShowError(QWidget* parent, const QString& action,
               const std::exception& error) {
  QString kind = QStringLiteral("Помилка");
  if (dynamic_cast<const FileError*>(&error) != nullptr)
    kind = QStringLiteral("Помилка файлу (FileError)");
  else if (dynamic_cast<const NotFoundError*>(&error) != nullptr)
    kind = QStringLiteral("Не знайдено (NotFoundError)");
  else if (dynamic_cast<const MemoryError*>(&error) != nullptr)
    kind = QStringLiteral("Помилка масиву (MemoryError)");
  QMessageBox box(QMessageBox::Warning, kind,
                  QStringLiteral("Не вдалося виконати дію «%1».").arg(action),
                  QMessageBox::Ok, parent);
  box.setInformativeText(QStringLiteral("Причина: ") + ToQ(error.what()));
  SetBoxIcon(&box, "warning");
  box.exec();
}

void ShowInfo(QWidget* parent, const QString& title, const QString& text) {
  QMessageBox box(QMessageBox::Information, title, text, QMessageBox::Ok,
                  parent);
  SetBoxIcon(&box, "success");
  box.exec();
}

void SetBoxIcon(QMessageBox* box, const char* icon_name) {
  box->setIconPixmap(
      QIcon(QStringLiteral(":/icons/%1.svg").arg(QLatin1String(icon_name)))
          .pixmap(48, 48));
}

bool ConfirmDanger(QWidget* parent, const QString& title, const QString& text,
                   const QString& accept_text) {
  QMessageBox box(QMessageBox::Question, title, text, QMessageBox::NoButton,
                  parent);
  QPushButton* accept =
      box.addButton(accept_text, QMessageBox::DestructiveRole);
  QPushButton* cancel =
      box.addButton(QStringLiteral("Скасувати"), QMessageBox::RejectRole);
  accept->setProperty("role", QStringLiteral("danger"));
  cancel->setProperty("role", QStringLiteral("secondary"));
  box.setDefaultButton(cancel);
  SetBoxIcon(&box, "question");
  box.exec();
  return box.clickedButton() == accept;
}
