// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: діалог «Про програму».

#ifndef GUI_ABOUT_DIALOG_H_
#define GUI_ABOUT_DIALOG_H_

#include <memory>

#include <QDialog>

namespace Ui {
class AboutDialog;
}

class AboutDialog : public QDialog {
  Q_OBJECT

 public:
  explicit AboutDialog(QWidget* parent);
  ~AboutDialog() override;

 private:
  std::unique_ptr<Ui::AboutDialog> ui_;
};

#endif  // GUI_ABOUT_DIALOG_H_
