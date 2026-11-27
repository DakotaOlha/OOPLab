// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: головне вікно – навігація, огляд, журнал, меню, панель стану.
//
// ЛР8 п.3: код дотримується Google C++ Style; виняток – конвенції Qt:
// макрос Q_OBJECT, ключові слова signals/emit, імена методів Qt
// (setupUi, changeEvent) і класів Ui::*, згенерованих uic з .ui-файлів.

#ifndef GUI_MAIN_WINDOW_H_
#define GUI_MAIN_WINDOW_H_

#include <array>
#include <memory>

#include <QMainWindow>
#include <QString>

class BankSystem;
class QButtonGroup;
class QLabel;
class SectionWindow;

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow {
  Q_OBJECT

 public:
  enum Section {
    kOverview,
    kClients,
    kProducts,
    kOrders,
    kAdministrator,
    kAnalytics,
    kFiles,
    kSectionCount
  };

  explicit MainWindow(QWidget* parent = nullptr);
  ~MainWindow() override;

  // Відкриває (за потреби створює) немодальне вікно розділу.
  SectionWindow* OpenSection(Section section);
  BankSystem* bank() const { return bank_.get(); }

 protected:
  void changeEvent(QEvent* event) override;

 private:
  SectionWindow* CreateSection(Section section);
  void SetupNavigation();
  void SetupMenu();
  void RefreshAll();
  void RefreshOverview();
  void AppendLog(const QString& text);
  void ShowStatus(const QString& text);
  void ShowAbout();

  std::unique_ptr<Ui::MainWindow> ui_;
  // ЛР8 п.1: головне вікно володіє моделлю; вікна розділів отримують лише
  // вказівник. Самі вікна – Qt-діти головного вікна (Qt знищить їх сам).
  std::unique_ptr<BankSystem> bank_;
  std::array<SectionWindow*, kSectionCount> sections_{};
  QButtonGroup* nav_group_;
  QLabel* counts_label_;
};

#endif  // GUI_MAIN_WINDOW_H_
