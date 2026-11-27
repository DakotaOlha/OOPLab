// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: вікно «Фінансові продукти» (ієрархія FinancialProduct, ЛР4–ЛР5).

#ifndef GUI_PRODUCTS_WINDOW_H_
#define GUI_PRODUCTS_WINDOW_H_

#include <memory>

#include "section_window.h"

class FinancialProduct;

namespace Ui {
class ProductsWindow;
}

class ProductsWindow : public SectionWindow {
  Q_OBJECT

 public:
  ProductsWindow(BankSystem* bank, QWidget* parent);
  ~ProductsWindow() override;

  void Refresh() override;

 private:
  FinancialProduct* SelectedProduct() const;
  void SelectProduct(int product_id);
  void UpdateActions();

  void AddProduct();
  void DeleteSelected();
  void RemoveExpensive();
  void ShowAll();

  std::unique_ptr<Ui::ProductsWindow> ui_;
};

#endif  // GUI_PRODUCTS_WINDOW_H_
