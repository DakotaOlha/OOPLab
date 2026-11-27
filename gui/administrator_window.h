// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: вікно «Адміністратор» (клас Administrator, ЛР3).

#ifndef GUI_ADMINISTRATOR_WINDOW_H_
#define GUI_ADMINISTRATOR_WINDOW_H_

#include <memory>

#include "section_window.h"

class Client;

namespace Ui {
class AdministratorWindow;
}

class AdministratorWindow : public SectionWindow {
  Q_OBJECT

 public:
  AdministratorWindow(BankSystem* bank, QWidget* parent);
  ~AdministratorWindow() override;

  void Refresh() override;

 private:
  Client* SelectedClient() const;
  void ShowClientDetails();
  void SubmitRequest();
  void CheckAllCards();

  std::unique_ptr<Ui::AdministratorWindow> ui_;
};

#endif  // GUI_ADMINISTRATOR_WINDOW_H_
