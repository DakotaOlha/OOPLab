// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація головного вікна.

#include "main_window.h"

#include <QButtonGroup>
#include <QDate>
#include <QEvent>
#include <QIcon>
#include <QLabel>
#include <QStatusBar>
#include <QTime>

#include "about_dialog.h"
#include "administrator_window.h"
#include "analytics_window.h"
#include "bank_system.h"
#include "clients_window.h"
#include "cout_capture.h"
#include "files_window.h"
#include "orders_payments_window.h"
#include "products_window.h"
#include "qt_helpers.h"
#include "ui_main_window.h"

namespace {

enum RecentColumn { kDate, kSender, kReceiver, kType, kAmount };

constexpr int kRecentPayments = 5;
constexpr int kStatusTimeoutMs = 8000;

}  // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      ui_(std::make_unique<Ui::MainWindow>()),
      nav_group_(new QButtonGroup(this)),
      counts_label_(new QLabel(this)) {
  ui_->setupUi(this);
  setWindowIcon(QIcon(QStringLiteral(":/icons/logo.svg")));
  statusBar()->addPermanentWidget(counts_label_);
  SetupTable(ui_->recent_payments_table, kReceiver);

  // ЛР8 п.1: конструктори класів ЛР3–ЛР7 друкують у cout – перехоплюємо
  // цей вивід, щоб показати створення демонстраційних даних у журналі.
  std::string startup_log;
  {
    CoutCapture capture;
    bank_ = std::make_unique<BankSystem>();
    bank_->LoadDemoData();
    startup_log = capture.Text();
  }
  ui_->subtitle_label->setText(
      QStringLiteral("Сьогодні %1 · адміністратор %2 · дані демонстраційні")
          .arg(QDate::currentDate().toString(QStringLiteral("dd.MM.yyyy")),
               ToQ(bank_->administrator_name())));

  SetupNavigation();
  SetupMenu();
  connect(ui_->clear_log_button, &QPushButton::clicked, ui_->log_text,
          &QPlainTextEdit::clear);
  connect(ui_->open_payments_button, &QPushButton::clicked, this, [this] {
    static_cast<OrdersPaymentsWindow*>(OpenSection(kOrders))->ShowHistoryTab();
  });

  AppendLog(QStringLiteral("Запуск: BankSystem і демонстраційні дані\n") +
            ToQ(startup_log).trimmed());
  RefreshOverview();
  ShowStatus(QStringLiteral("Готово. Виберіть розділ на бічній панелі або "
                            "в меню «Розділи»."));
}

// Вікна розділів видаляються раніше за BankSystem, бо працюють з нею.
MainWindow::~MainWindow() {
  for (SectionWindow*& section : sections_) {
    delete section;
    section = nullptr;
  }
}

void MainWindow::SetupNavigation() {
  const std::array<QPushButton*, kSectionCount> buttons = {
      ui_->nav_overview_button, ui_->nav_clients_button,
      ui_->nav_products_button, ui_->nav_orders_button,
      ui_->nav_administrator_button, ui_->nav_analytics_button,
      ui_->nav_files_button};
  const std::array<const char*, kSectionCount> icons = {
      "home", "users", "layers", "receipt", "shield", "chart", "file"};
  for (int i = 0; i < kSectionCount; ++i) {
    buttons[i]->setIcon(
        QIcon(QStringLiteral(":/icons/%1.svg").arg(QLatin1String(icons[i]))));
    buttons[i]->setIconSize(QSize(20, 20));
    nav_group_->addButton(buttons[i], i);
  }
  nav_group_->setExclusive(true);
  ui_->nav_about_button->setIcon(QIcon(QStringLiteral(":/icons/info.svg")));
  ui_->nav_about_button->setIconSize(QSize(20, 20));

  // ЛР8 п.1: сигнал idClicked групи кнопок передає номер розділу.
  connect(nav_group_, &QButtonGroup::idClicked, this, [this](int id) {
    if (id == kOverview) {
      raise();
      activateWindow();
      RefreshOverview();
    } else {
      OpenSection(static_cast<Section>(id));
    }
  });
  connect(ui_->nav_about_button, &QPushButton::clicked, this,
          &MainWindow::ShowAbout);
}

void MainWindow::SetupMenu() {
  const std::array<QAction*, kSectionCount> actions = {
      ui_->overview_action, ui_->clients_action, ui_->products_action,
      ui_->orders_action,   ui_->administrator_action,
      ui_->analytics_action, ui_->files_action};
  for (int i = 0; i < kSectionCount; ++i) {
    // Гарячі клавіші розділів працюють і з вікон розділів.
    actions[i]->setShortcutContext(Qt::ApplicationShortcut);
    connect(actions[i], &QAction::triggered, this,
            [this, i] { nav_group_->button(i)->click(); });
  }
  ui_->about_action->setShortcutContext(Qt::ApplicationShortcut);
  connect(ui_->about_action, &QAction::triggered, this,
          &MainWindow::ShowAbout);
  connect(ui_->exit_action, &QAction::triggered, this, &QWidget::close);
  connect(ui_->save_product_action, &QAction::triggered, this, [this] {
    static_cast<FilesWindow*>(OpenSection(kFiles))->SaveProduct();
  });
  connect(ui_->load_product_action, &QAction::triggered, this, [this] {
    static_cast<FilesWindow*>(OpenSection(kFiles))->LoadProduct();
  });
}

SectionWindow* MainWindow::CreateSection(Section section) {
  SectionWindow* window = nullptr;
  switch (section) {
    case kClients:
      window = new ClientsWindow(bank_.get(), this);
      break;
    case kProducts:
      window = new ProductsWindow(bank_.get(), this);
      break;
    case kOrders:
      window = new OrdersPaymentsWindow(bank_.get(), this);
      break;
    case kAdministrator:
      window = new AdministratorWindow(bank_.get(), this);
      break;
    case kAnalytics:
      window = new AnalyticsWindow(bank_.get(), this);
      break;
    case kFiles:
      window = new FilesWindow(bank_.get(), this);
      break;
    default:
      return nullptr;
  }
  // ЛР8 п.1: будь-яка зміна даних в одному вікні оновлює огляд і всі
  // відкриті вікна – так немодальні вікна показують узгоджений стан.
  connect(window, &SectionWindow::dataChanged, this, &MainWindow::RefreshAll);
  connect(window, &SectionWindow::logMessage, this, &MainWindow::AppendLog);
  connect(window, &SectionWindow::statusMessage, this,
          &MainWindow::ShowStatus);
  connect(window, &SectionWindow::activated, this,
          [this, section] { nav_group_->button(section)->setChecked(true); });
  return window;
}

SectionWindow* MainWindow::OpenSection(Section section) {
  if (section <= kOverview || section >= kSectionCount) return nullptr;
  SectionWindow*& window = sections_[section];
  if (window == nullptr)
    window = CreateSection(section);
  else
    window->Refresh();
  window->show();
  window->raise();
  window->activateWindow();
  nav_group_->button(section)->setChecked(true);
  return window;
}

void MainWindow::changeEvent(QEvent* event) {
  if (event->type() == QEvent::ActivationChange && isActiveWindow())
    ui_->nav_overview_button->setChecked(true);
  QMainWindow::changeEvent(event);
}

void MainWindow::RefreshAll() {
  RefreshOverview();
  for (SectionWindow* window : sections_) {
    if (window != nullptr && window->isVisible()) window->Refresh();
  }
}

// ЛР8 п.2: картки-показники – статичні лічильники класів ЛР3–ЛР5.
void MainWindow::RefreshOverview() {
  int blocked = 0;
  for (const Client& client : bank_->clients())
    blocked += client.card().is_blocked() ? 1 : 0;
  const auto clients = static_cast<int>(bank_->clients().size());
  const auto products = static_cast<int>(bank_->products().size());
  const History<PaymentRecord>& history = bank_->payments();

  ui_->clients_metric_value->setText(QString::number(clients));
  ui_->clients_metric_detail->setText(
      QStringLiteral("Заблокованих карток: %1").arg(blocked));
  ui_->products_metric_value->setText(QString::number(products));
  ui_->products_metric_detail->setText(
      QStringLiteral("з %1 місць у ProductStore")
          .arg(BankSystem::kProductCapacity));
  ui_->payments_metric_value->setText(
      Money(history.IsEmpty() ? 0.0 : history.Total().amount()));
  ui_->payments_metric_detail->setText(
      QStringLiteral("Платежів в історії: %1").arg(history.Size()));
  ui_->alive_metric_value->setText(
      QStringLiteral("Карток: %1 · Продуктів: %2")
          .arg(CreditCard::alive_count())
          .arg(FinancialProduct::alive_count()));
  ui_->alive_metric_detail->setText(
      QStringLiteral("Клієнтів: %1 · створено карток: %2, продуктів: %3")
          .arg(Client::alive_count())
          .arg(CreditCard::created_count())
          .arg(FinancialProduct::created_count()));
  ui_->alive_metric_card->setToolTip(QStringLiteral(
      "Статичні лічильники CreditCard::alive_count(), "
      "FinancialProduct::alive_count() і Client::alive_count()"));

  QTableWidget* table = ui_->recent_payments_table;
  table->setRowCount(0);
  const int size = static_cast<int>(history.Size());
  for (int i = size - 1; i >= 0 && i >= size - kRecentPayments; --i) {
    const PaymentRecord& record = history[i];
    const int row = table->rowCount();
    table->insertRow(row);
    table->setItem(row, kDate, TextItem(ToQ(record.date())));
    table->setItem(row, kSender, TextItem(ToQ(record.sender())));
    table->setItem(row, kReceiver, TextItem(ToQ(record.receiver())));
    table->setItem(row, kType, TextItem(PaymentTypeName(record.type())));
    table->setItem(row, kAmount, MoneyItem(record.amount()));
  }
  counts_label_->setText(
      QStringLiteral("Клієнтів: %1 · Продуктів: %2 · Замовлень: %3 · "
                     "Платежів: %4")
          .arg(clients)
          .arg(products)
          .arg(bank_->orders().size())
          .arg(history.Size()));
}

void MainWindow::AppendLog(const QString& text) {
  const QString time =
      QTime::currentTime().toString(QStringLiteral("HH:mm:ss"));
  ui_->log_text->appendPlainText(QStringLiteral("[%1] %2").arg(time, text));
}

void MainWindow::ShowStatus(const QString& text) {
  statusBar()->showMessage(text, kStatusTimeoutMs);
}

void MainWindow::ShowAbout() {
  AboutDialog dialog(this);
  dialog.exec();
}
