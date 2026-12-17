#pragma once
#include <cstddef>
#include <string>

// Общие операции над строками ввода и вывода.
// Работают с UTF-8 как с набором байтов, не разбирая кодовые точки.
std::string normalizeSpaces(const std::string& text);
std::string trim(const std::string& text);
std::string collapseSpaces(const std::string& text);
std::size_t utf8Length(const std::string& text);
std::string fitWidth(const std::string& text, std::size_t width);
