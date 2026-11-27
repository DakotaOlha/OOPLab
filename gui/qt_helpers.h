// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: допоміжні функції – рядки, гроші, таблиці, повідомлення.

#ifndef GUI_QT_HELPERS_H_
#define GUI_QT_HELPERS_H_

#include <exception>
#include <string>

#include <QString>

#include "payment.h"

class QLabel;
class QMessageBox;
class QTableWidget;
class QTableWidgetItem;
class QWidget;

// ЛР8 п.1: класи ЛР3–ЛР7 зберігають текст у std::string (UTF-8), Qt – у
// QString (UTF-16); перетворення лише через fromStdString/toStdString,
// тому кирилиця не псується.
inline QString ToQ(const std::string& text) {
  return QString::fromStdString(text);
}
inline std::string ToStd(const QString& text) { return text.toStdString(); }

// «12 450,00 грн» – українська локаль, два знаки після коми.
QString Money(double amount);
QString PaymentTypeName(PaymentType type);
// Назва класу (TypeName) → зрозуміла українська назва типу продукту.
QString ProductTypeTitle(const std::string& type_name);

QTableWidgetItem* TextItem(const QString& text);
// ЛР8 п.2: гроші вирівняні праворуч, число – у Qt::UserRole.
QTableWidgetItem* MoneyItem(double amount);
QTableWidgetItem* NumberItem(int value);
void SetupTable(QTableWidget* table, int stretch_column);
int SelectedRow(const QTableWidget* table);

// ЛР8 п.2: зворотний зв'язок – стан «success»/«error» підхоплює theme.qss.
void ShowResult(QLabel* label, const QString& text, bool success);
void ShowError(QWidget* parent, const QString& action,
               const std::exception& error);
void ShowInfo(QWidget* parent, const QString& title, const QString& text);
// Власні SVG-значки замість стандартних (жовтий значок Fusion – поза палітрою).
void SetBoxIcon(QMessageBox* box, const char* icon_name);
bool ConfirmDanger(QWidget* parent, const QString& title,
                   const QString& text, const QString& accept_text);

// Перевизначає динамічну властивість і застосовує QSS повторно.
void SetStyleProperty(QWidget* widget, const char* name, const QString& value);

#endif  // GUI_QT_HELPERS_H_
