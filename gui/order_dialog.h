// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: діалог створення замовлення.

#ifndef GUI_ORDER_DIALOG_H_
#define GUI_ORDER_DIALOG_H_

#include <memory>
#include <string>

#include <QDialog>

namespace Ui {
class OrderDialog;
}

class OrderDialog : public QDialog {
  Q_OBJECT

 public:
  explicit OrderDialog(QWidget* parent);
  ~OrderDialog() override;

  std::string description() const;
  double amount() const;

 private:
  void UpdateOkButton();

  std::unique_ptr<Ui::OrderDialog> ui_;
};

#endif  // GUI_ORDER_DIALOG_H_
