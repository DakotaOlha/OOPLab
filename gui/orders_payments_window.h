// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: вікно «Замовлення та платежі» (Order, Payment, History, ЛР3, ЛР6).

#ifndef GUI_ORDERS_PAYMENTS_WINDOW_H_
#define GUI_ORDERS_PAYMENTS_WINDOW_H_

#include <memory>

#include <QList>

#include "section_window.h"

namespace Ui {
class OrdersPaymentsWindow;
}

class OrdersPaymentsWindow : public SectionWindow {
  Q_OBJECT

 public:
  OrdersPaymentsWindow(BankSystem* bank, QWidget* parent);
  ~OrdersPaymentsWindow() override;

  void Refresh() override;
  void ShowHistoryTab();

 private:
  QList<int> SelectedOrderIds() const;
  void SelectOrder(int order_id);
  void RefreshOrders();
  void RefreshPayers();
  void RefreshHistory();
  void UpdateActions();

  void NewOrder();
  void CombineOrders();
  void DiscountOrder();
  void PayOrder();
  void SearchPayment();

  std::unique_ptr<Ui::OrdersPaymentsWindow> ui_;
};

#endif  // GUI_ORDERS_PAYMENTS_WINDOW_H_
