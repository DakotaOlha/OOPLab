// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: діалог створення клієнта з карткою.

#ifndef GUI_CLIENT_DIALOG_H_
#define GUI_CLIENT_DIALOG_H_

#include <memory>
#include <string>

#include <QDialog>

#include "bank_system.h"

namespace Ui {
class ClientDialog;
}

class ClientDialog : public QDialog {
  Q_OBJECT

 public:
  ClientDialog(const std::string& account_number,
               const std::string& card_number, QWidget* parent);
  ~ClientDialog() override;

  BankSystem::ClientData data() const;

 private:
  void UpdateOkButton();

  std::unique_ptr<Ui::ClientDialog> ui_;
};

#endif  // GUI_CLIENT_DIALOG_H_
