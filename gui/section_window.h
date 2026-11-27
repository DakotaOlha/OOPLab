// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: базовий клас немодальних вікон розділів.

#ifndef GUI_SECTION_WINDOW_H_
#define GUI_SECTION_WINDOW_H_

#include <exception>
#include <string>

#include <QString>
#include <QWidget>

#include "cout_capture.h"

class BankSystem;

// ЛР8 п.1: спільна поведінка всіх вікон розділів – доступ до BankSystem,
// виконання дії з перехопленням std::cout і обробкою винятків, сигнали
// для головного вікна (журнал, панель стану, оновлення інших вікон).
class SectionWindow : public QWidget {
  Q_OBJECT

 public:
  SectionWindow(BankSystem* bank, QWidget* parent);

  // Перечитати дані з BankSystem у таблиці й поля вікна.
  virtual void Refresh() = 0;

 signals:
  void dataChanged();
  void logMessage(const QString& text);
  void statusMessage(const QString& text);
  void activated();

 protected:
  // ЛР8 п.2: виконує дію над класами ЛР3–ЛР7; вивід cout іде в журнал,
  // виняток – у QMessageBox. Повертає false, якщо був виняток.
  template <typename Action>
  bool RunAction(const QString& title, Action action);

  // Відмова без винятку (метод повернув false): причина – з виводу cout.
  void ShowRefusal(const QString& title);

  void changeEvent(QEvent* event) override;

  // Текст cout і повідомлення винятку останньої дії RunAction.
  QString last_output_;
  QString last_error_;
  // Не володіє: BankSystem належить головному вікну і живе довше за вікна.
  BankSystem* bank_;

 private:
  void Publish(const QString& title, const std::string& output,
               std::exception_ptr failure);
};

template <typename Action>
bool SectionWindow::RunAction(const QString& title, Action action) {
  std::exception_ptr failure;
  std::string output;
  {
    CoutCapture capture;
    try {
      action();
    } catch (...) {
      failure = std::current_exception();
    }
    output = capture.Text();
  }
  Publish(title, output, failure);
  return failure == nullptr;
}

#endif  // GUI_SECTION_WINDOW_H_
