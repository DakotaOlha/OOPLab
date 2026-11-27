// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: діалог створення продукту будь-якого з 7 типів ієрархії ЛР5.

#ifndef GUI_PRODUCT_DIALOG_H_
#define GUI_PRODUCT_DIALOG_H_

#include <memory>

#include <QDialog>

class FinancialProduct;

namespace Ui {
class ProductDialog;
}

class ProductDialog : public QDialog {
  Q_OBJECT

 public:
  explicit ProductDialog(QWidget* parent);
  ~ProductDialog() override;

  // ЛР8 п.1: створює об'єкт вибраного класу через new; володіння одразу
  // передається викликачу (далі – ProductStore::AddDynamic).
  FinancialProduct* CreateProduct() const;

 private:
  void OnTypeChanged(int index);
  void UpdateOkButton();

  std::unique_ptr<Ui::ProductDialog> ui_;
};

#endif  // GUI_PRODUCT_DIALOG_H_
