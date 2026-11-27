// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація базового класу вікон розділів.

#include "section_window.h"

#include <QEvent>
#include <QKeySequence>
#include <QMessageBox>
#include <QShortcut>

#include "qt_helpers.h"

SectionWindow::SectionWindow(BankSystem* bank, QWidget* parent)
    : QWidget(parent), bank_(bank) {
  // ЛР8 п.1: прапорець Qt::Window робить дочірній віджет окремим вікном;
  // Qt-батько (головне вікно) знищить його автоматично.
  setWindowFlag(Qt::Window);
  // ЛР8 п.2: Esc закриває вікно розділу, як і діалоги.
  auto* close_shortcut = new QShortcut(QKeySequence::Cancel, this);
  connect(close_shortcut, &QShortcut::activated, this, &QWidget::close);
}

void SectionWindow::changeEvent(QEvent* event) {
  if (event->type() == QEvent::ActivationChange && isActiveWindow())
    emit activated();
  QWidget::changeEvent(event);
}

void SectionWindow::Publish(const QString& title, const std::string& output,
                            std::exception_ptr failure) {
  last_output_ = ToQ(output).trimmed();
  last_error_.clear();
  QString log = title;
  if (!output.empty()) log += QStringLiteral("\n") + ToQ(output).trimmed();
  if (failure) {
    try {
      std::rethrow_exception(failure);
    } catch (const std::exception& error) {
      last_error_ = ToQ(error.what());
      log += QStringLiteral("\n  Виняток: ") + ToQ(error.what());
      emit logMessage(log);
      emit statusMessage(QStringLiteral("Помилка: ") + ToQ(error.what()));
      emit dataChanged();
      ShowError(this, title, error);
      return;
    } catch (...) {
      log += QStringLiteral("\n  Невідомий виняток");
    }
  }
  emit logMessage(log);
  emit statusMessage(title + QStringLiteral(" – виконано"));
  emit dataChanged();
}

void SectionWindow::ShowRefusal(const QString& title) {
  emit statusMessage(title + QStringLiteral(" – відхилено"));
  QMessageBox box(QMessageBox::Information,
                  QStringLiteral("Операцію відхилено"),
                  QStringLiteral("Операцію «%1» не виконано.").arg(title),
                  QMessageBox::Ok, this);
  box.setInformativeText(last_output_);
  SetBoxIcon(&box, "warning");
  box.exec();
}
