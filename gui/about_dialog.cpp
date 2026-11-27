// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація діалогу «Про програму».

#include "about_dialog.h"

#include <QIcon>

#include "ui_about_dialog.h"

AboutDialog::AboutDialog(QWidget* parent)
    : QDialog(parent), ui_(std::make_unique<Ui::AboutDialog>()) {
  ui_->setupUi(this);
  ui_->logo_label->setPixmap(
      QIcon(QStringLiteral(":/icons/logo.svg")).pixmap(64, 64));
  ui_->about_text->setText(QStringLiteral(
      "<p>Графічний інтерфейс до консольної програми лабораторних робіт "
      "№3–7 «Система Платежі».</p>"
      "<p><b>Розділи:</b> клієнти та картки, фінансові продукти, замовлення "
      "та платежі, адміністратор, аналітика STL, файли продуктів.</p>"
      "<p><b>Технології:</b> C++17, Qt %1 Widgets, CMake, MinGW. Класи "
      "ЛР3–ЛР7 підключено як бібліотеку payment_core без змін.</p>"
      "<p><b>Гарячі клавіші:</b> Ctrl+1…Ctrl+6 – розділи, Ctrl+N – створити, "
      "Esc – закрити вікно, F1 – ця довідка.</p>")
                               .arg(QString::fromLatin1(qVersion())));
  connect(ui_->ok_button, &QPushButton::clicked, this, &QDialog::accept);
}

AboutDialog::~AboutDialog() = default;
