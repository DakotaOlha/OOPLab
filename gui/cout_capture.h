// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: RAII-перехоплення std::cout для журналу графічного інтерфейсу.

#ifndef GUI_COUT_CAPTURE_H_
#define GUI_COUT_CAPTURE_H_

#include <sstream>
#include <streambuf>
#include <string>

// ЛР8 п.1: на час життя об'єкта весь вивід класів ЛР3–ЛР7 у std::cout
// потрапляє у внутрішній буфер; деструктор повертає старий буфер навіть
// при винятку.
class CoutCapture {
 public:
  CoutCapture();
  ~CoutCapture();
  CoutCapture(const CoutCapture&) = delete;
  CoutCapture& operator=(const CoutCapture&) = delete;

  std::string Text() const { return buffer_.str(); }

 private:
  std::ostringstream buffer_;
  std::streambuf* previous_;
};

#endif  // GUI_COUT_CAPTURE_H_
