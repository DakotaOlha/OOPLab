// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: модель даних графічного інтерфейсу (спільний стан усіх вікон).

#ifndef GUI_BANK_SYSTEM_H_
#define GUI_BANK_SYSTEM_H_

#include <list>
#include <string>

#include "administrator.h"
#include "client.h"
#include "financial_product.h"
#include "history.h"
#include "order.h"
#include "payment.h"
#include "payment_record.h"
#include "product_store.h"

// ЛР8 п.1: ядро без Qt – лише класи ЛР3–ЛР7. Помилки повідомляються
// винятками ЛР5 (NotFoundError, MemoryError) і std::invalid_argument.
// Клієнти і замовлення – у std::list, бо Administrator і Payment зберігають
// на них покажчики/посилання, а адреси елементів list не змінюються.
class BankSystem {
 public:
  static constexpr int kProductCapacity = 32;

  struct ClientData {
    std::string first_name;
    std::string last_name;
    std::string phone;
    std::string account_number;
    double account_balance = 0.0;
    std::string card_number;
    std::string bank_name;
    std::string card_type;
    int expiry_year = kMinExpiryYear;
    double credit_limit = 0.0;
  };

  BankSystem();
  ~BankSystem() = default;
  BankSystem(const BankSystem&) = delete;
  BankSystem& operator=(const BankSystem&) = delete;

  void LoadDemoData();

  const std::list<Client>& clients() const { return clients_; }
  Client& AddClient(const ClientData& data);
  Client& FindClient(int client_id);
  std::string NextAccountNumber() const;
  std::string NextCardNumber() const;

  // ЛР8 п.1: ProductStore володіє продуктами – AddProduct приймає володіння
  // (при переповненні сам ProductStore знищує об'єкт і кидає MemoryError).
  ProductStore& products() { return products_; }
  const ProductStore& products() const { return products_; }
  void AddProduct(FinancialProduct* product);
  FinancialProduct& FindProduct(int product_id);

  const std::list<Order>& orders() const { return orders_; }
  Order& AddOrder(const std::string& description, double amount);
  Order& FindOrder(int order_id);
  Order& CombineOrders(int first_id, int second_id);
  Order& DiscountOrder(int order_id, double discount);
  bool PayOrder(int order_id, int client_id, PaymentType type);

  const History<PaymentRecord>& payments() const { return payments_; }
  void AddPaymentRecord(const PaymentRecord& record);

  Administrator& administrator() { return administrator_; }
  const std::string& administrator_name() const { return admin_name_; }

  static std::string Today();

 private:
  std::list<Client> clients_;
  ProductStore products_;
  std::list<Order> orders_;
  History<PaymentRecord> payments_;
  std::string admin_name_;
  Administrator administrator_;
  int next_client_id_;
  int next_order_id_;
  int next_payment_id_;
};

#endif  // GUI_BANK_SYSTEM_H_
