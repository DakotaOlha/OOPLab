// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: вікно «Аналітика платежів» (алгоритми STL і функтори, ЛР7).

#ifndef GUI_ANALYTICS_WINDOW_H_
#define GUI_ANALYTICS_WINDOW_H_

#include <memory>

#include "section_window.h"

namespace Ui {
class AnalyticsWindow;
}

class AnalyticsWindow : public SectionWindow {
  Q_OBJECT

 public:
  AnalyticsWindow(BankSystem* bank, QWidget* parent);
  ~AnalyticsWindow() override;

  void Refresh() override;

 private:
  void Calculate(bool log_result);
  void ResetParameters();
  void ValidateRange();

  std::unique_ptr<Ui::AnalyticsWindow> ui_;
};

#endif  // GUI_ANALYTICS_WINDOW_H_
