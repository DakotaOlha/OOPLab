// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: вікно «Клієнти та картки» (класи Client і CreditCard, ЛР3, ЛР6).

#ifndef GUI_CLIENTS_WINDOW_H_
#define GUI_CLIENTS_WINDOW_H_

#include <memory>

#include "section_window.h"

class Client;

namespace Ui {
class ClientsWindow;
}

class ClientsWindow : public SectionWindow {
  Q_OBJECT

 public:
  ClientsWindow(BankSystem* bank, QWidget* parent);
  ~ClientsWindow() override;

  void Refresh() override;

 private:
  Client* SelectedClient() const;
  void SelectClient(int client_id);
  void UpdateActions();

  void AddClient();
  void TopUp();
  void Pay();
  void Transfer();
  void ChangeExpiry(bool extend);
  void ChangeLimit();
  void ToggleBlock();

  std::unique_ptr<Ui::ClientsWindow> ui_;
};

#endif  // GUI_CLIENTS_WINDOW_H_
