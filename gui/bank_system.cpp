// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація моделі даних і демонстраційного наповнення.

#include "bank_system.h"

#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#include "credit_account.h"
#include "current_account.h"
#include "exceptions.h"
#include "installment_plan.h"
#include "insurance.h"
#include "loyalty_program.h"
#include "premium_account.h"
#include "savings_account.h"

namespace {

constexpr char kAdministratorName[] = "Коваленко";

std::string FullName(const Client& client) {
  return client.first_name_ + " " + client.last_name_;
}

}  // namespace

BankSystem::BankSystem()
    : products_(kProductCapacity),
      payments_("Історія платежів"),
      admin_name_(kAdministratorName),
      administrator_(admin_name_),
      next_client_id_(1),
      next_order_id_(101),
      next_payment_id_(1) {}

void BankSystem::LoadDemoData() {
  const ClientData demo_clients[] = {
      {"Олена", "Шевченко", "+380501112233", "UA213052990000026001", 15000.0,
       "4149 4390 1234 5678", "ПриватБанк", "Visa", 2029, 20000.0},
      {"Андрій", "Коваль", "+380672223344", "UA303220010000026002", 8000.0,
       "5375 4141 2345 6789", "Монобанк", "Mastercard", 2028, 10000.0},
      {"Марія", "Бондар", "+380933334455", "UA103004650000026003", 2500.0,
       "4405 8858 3456 7890", "Ощадбанк", "Visa", 2027, 5000.0},
      {"Ігор", "Мельник", "+380954445566", "UA453348510000026004", 30000.0,
       "5168 7422 4567 8901", "ПУМБ", "Mastercard", 2030, 50000.0},
  };
  for (const ClientData& data : demo_clients) AddClient(data);
  FindClient(1).mutable_card() += 3200.0;
  FindClient(2).mutable_card() -= 1450.0;
  FindClient(4).mutable_card() += 12000.0;

  AddProduct(new CurrentAccount("Шевченко", "ПриватБанк", "грн",
                                "UA213052990000026001", 15000.0, 2021,
                                "4149 4390 1234 5678", 5000.0, 45.0, 30000.0));
  AddProduct(new SavingsAccount("Коваль", "Монобанк", "грн",
                                "UA303220010000027010", 40000.0, 2024, 12.5,
                                12, 1000.0));
  auto* credit = new CreditAccount("Бондар", "Ощадбанк", "грн",
                                   "UA103004650000028020", 0.0, 2025,
                                   30000.0, 3.2, 0);
  AddProduct(credit);
  credit->Borrow(12000.0);
  AddProduct(new InstallmentPlan("Мельник", "ПУМБ", "UA453348510000029030",
                                 2000.0, 2026, 0.0, "Ноутбук", 36000.0, 12,
                                 3));
  AddProduct(new Insurance("Шевченко", 2026, "INS-2026-0141",
                           "СК «Надійний захист»", 500000.0, 0.9, 3));
  auto* loyalty = new LoyaltyProgram("Коваль", "Кешбек+", "Silver", 1.5, 3,
                                     2025);
  AddProduct(loyalty);
  loyalty->AddPurchase(5400.0);
  AddProduct(new PremiumAccount("Мельник", "UA453348510000026099", 85000.0,
                                2023, "5168 7422 9999 0001", 20000.0,
                                "INS-PREM-0007", 1000000.0, "Premium Club",
                                3.0, 2023));

  AddOrder("Оплата комунальних послуг", 1850.40);
  AddOrder("Інтернет і телебачення", 420.00);
  AddOrder("Побутова техніка", 12999.00);
  AddOrder("Авіаквитки Київ–Львів", 3640.00);
  AddOrder("Онлайн-курс з C++", 2400.00);

  const PaymentRecord demo_payments[] = {
      {"2026-09-03", 1250.00, PaymentType::kCard, "Олена Шевченко",
       "Замовлення #91"},
      {"2026-09-17", 4800.00, PaymentType::kAccount, "Ігор Мельник",
       "Замовлення #92"},
      {"2026-10-02", 640.50, PaymentType::kCard, "Андрій Коваль",
       "Замовлення #93"},
      {"2026-10-21", 9900.00, PaymentType::kAccount, "Ігор Мельник",
       "Замовлення #94"},
      {"2026-11-05", 320.00, PaymentType::kCard, "Марія Бондар",
       "Замовлення #95"},
      {"2026-11-19", 2150.75, PaymentType::kCard, "Олена Шевченко",
       "Замовлення #96"},
  };
  for (const PaymentRecord& record : demo_payments) payments_.Add(record);
}

Client& BankSystem::AddClient(const ClientData& data) {
  if (data.first_name.empty() || data.last_name.empty())
    throw std::invalid_argument("ім'я і прізвище клієнта обов'язкові");
  for (const Client& client : clients_) {
    if (client.card().number() == data.card_number)
      throw std::invalid_argument("картка " + data.card_number +
                                  " вже належить клієнту " +
                                  FullName(client));
  }
  const CreditCard card(data.card_number, data.bank_name, data.card_type,
                        data.expiry_year, data.credit_limit);
  clients_.emplace_back(next_client_id_++, data.first_name, data.last_name,
                        data.phone, data.account_number,
                        data.account_balance, card);
  Client& client = clients_.back();
  administrator_.AddClient(&client);
  return client;
}

Client& BankSystem::FindClient(int client_id) {
  for (Client& client : clients_) {
    if (client.client_id() == client_id) return client;
  }
  throw NotFoundError("клієнта з ID " + std::to_string(client_id) +
                      " не знайдено");
}

std::string BankSystem::NextAccountNumber() const {
  std::ostringstream out;
  out << "UA9930000000000260" << std::setw(2) << std::setfill('0')
      << next_client_id_ % 100;
  return out.str();
}

std::string BankSystem::NextCardNumber() const {
  std::ostringstream out;
  out << "4000 1234 5678 " << std::setw(4) << std::setfill('0')
      << 1000 + next_client_id_;
  return out.str();
}

void BankSystem::AddProduct(FinancialProduct* product) {
  products_.AddDynamic(product);
}

FinancialProduct& BankSystem::FindProduct(int product_id) {
  FinancialProduct* product = products_.FindIf(
      [product_id](const FinancialProduct& p) { return p.id() == product_id; });
  if (product == nullptr)
    throw NotFoundError("продукту №" + std::to_string(product_id) +
                        " немає в масиві");
  return *product;
}

Order& BankSystem::AddOrder(const std::string& description, double amount) {
  if (description.empty())
    throw std::invalid_argument("опис замовлення не може бути порожнім");
  if (amount <= 0.0)
    throw std::invalid_argument("сума замовлення має бути додатною");
  orders_.emplace_back(next_order_id_++, description, amount);
  return orders_.back();
}

Order& BankSystem::FindOrder(int order_id) {
  for (Order& order : orders_) {
    if (order.id() == order_id) return order;
  }
  throw NotFoundError("замовлення #" + std::to_string(order_id) +
                      " не знайдено");
}

// ЛР8 п.1: Order::operator+ дає об'єднане замовлення; воно отримує новий
// номер, а два вихідні замовлення вилучаються зі списку.
Order& BankSystem::CombineOrders(int first_id, int second_id) {
  if (first_id == second_id)
    throw std::invalid_argument("не можна об'єднати замовлення саме з собою");
  const Order& first = FindOrder(first_id);
  const Order& second = FindOrder(second_id);
  if (first.is_paid() || second.is_paid())
    throw std::invalid_argument("об'єднувати можна лише неоплачені "
                                "замовлення");
  const Order combined = first + second;
  orders_.remove_if([first_id, second_id](const Order& order) {
    return order.id() == first_id || order.id() == second_id;
  });
  orders_.emplace_back(next_order_id_++, combined.description(),
                       combined.amount());
  return orders_.back();
}

Order& BankSystem::DiscountOrder(int order_id, double discount) {
  Order& order = FindOrder(order_id);
  if (order.is_paid())
    throw std::invalid_argument("знижку не можна застосувати до оплаченого "
                                "замовлення");
  if (discount <= 0.0)
    throw std::invalid_argument("знижка має бути додатною");
  order = order - discount;
  return order;
}

// ЛР8 п.1: Payment – клас асоціації ЛР3; живе лише під час операції,
// а результат зберігається в History<PaymentRecord>.
bool BankSystem::PayOrder(int order_id, int client_id, PaymentType type) {
  Order& order = FindOrder(order_id);
  Client& client = FindClient(client_id);
  Payment payment(next_payment_id_++, Today(), type, client, order);
  if (!payment.Execute()) return false;
  payment.Print();
  payments_.Add(PaymentRecord(Today(), order.amount(), type, FullName(client),
                              "Замовлення #" + std::to_string(order.id())));
  return true;
}

void BankSystem::AddPaymentRecord(const PaymentRecord& record) {
  payments_.Add(record);
}

std::string BankSystem::Today() {
  const std::time_t now = std::time(nullptr);
  char text[11] = {};
  std::strftime(text, sizeof(text), "%Y-%m-%d", std::localtime(&now));
  return text;
}
