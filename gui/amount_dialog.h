// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: діалог введення суми (поповнення, оплата, ліміт, переказ).

#ifndef GUI_AMOUNT_DIALOG_H_
#define GUI_AMOUNT_DIALOG_H_

#include <memory>

#include <QDialog>
#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>

namespace Ui {
class AmountDialog;
}

// ЛР8 п.1: одна форма для всіх операцій із сумою; рядки «Отримувач» і
// «Спосіб» з'являються лише тоді, коли вони потрібні операції.
class AmountDialog : public QDialog {
  Q_OBJECT

 public:
  explicit AmountDialog(QWidget* parent);
  ~AmountDialog() override;

  void Configure(const QString& title, const QString& prompt, double minimum,
                 double maximum, double value, const QString& suffix);
  void SetRecipients(const QList<QPair<QString, int>>& recipients);
  void SetModes(const QStringList& modes);
  void SetHint(const QString& hint);

  double amount() const;
  int recipient_id() const;
  int mode() const;

 private:
  void UpdateOkButton();

  std::unique_ptr<Ui::AmountDialog> ui_;
};

#endif  // GUI_AMOUNT_DIALOG_H_
