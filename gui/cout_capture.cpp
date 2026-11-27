// Лабораторна робота №8, третій рівень, варіант 14 «Система Платежі».
// ЛР8 п.1: реалізація RAII-перехоплення std::cout.

#include "cout_capture.h"

#include <iostream>

// rdbuf() підміняє лише приймач символів: прапорці форматування std::cout
// (std::fixed, setprecision у класах ЛР3–ЛР7) не змінюються.
CoutCapture::CoutCapture() : previous_(std::cout.rdbuf(buffer_.rdbuf())) {}

CoutCapture::~CoutCapture() { std::cout.rdbuf(previous_); }
