#pragma once
#include <string>

// Денежная сумма хранится в копейках целым числом,
// чтобы избежать ошибок округления чисел с плавающей точкой.
using Money = long long;

// Разбирает "1 234,56", "1234.56" или "12". Бросает invalid_argument/overflow_error.
Money parseMoney(const std::string& text);

// Форматирует сумму в рублях: "1 234,56".
std::string formatMoney(Money amount);

// Форматирует сумму с подписью: "1 234,56 руб.".
std::string formatRubles(Money amount);
