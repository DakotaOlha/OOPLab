// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: вікно «Файли продуктів» (WriteProduct, ReadProduct, Service, ЛР5).

#ifndef GUI_FILES_WINDOW_H_
#define GUI_FILES_WINDOW_H_

#include <memory>

#include <QString>

#include "section_window.h"

class FinancialProduct;

namespace Ui {
class FilesWindow;
}

class FilesWindow : public SectionWindow {
  Q_OBJECT

 public:
  FilesWindow(BankSystem* bank, QWidget* parent);
  ~FilesWindow() override;

  void Refresh() override;
  void SaveProduct();
  void LoadProduct();

 private:
  FinancialProduct* SelectedProduct() const;
  void UpdateProductInfo();
  void RunService();
  QString AskSavePath(const QString& title);
  void ShowFile(const QString& path);
  void Finish(bool ok, const QString& success_text);

  std::unique_ptr<Ui::FilesWindow> ui_;
  QString last_dir_;
};

#endif  // GUI_FILES_WINDOW_H_
