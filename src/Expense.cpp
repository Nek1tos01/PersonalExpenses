#include "Expense.h"
#include "Text.h"
#include <stdexcept>

namespace {
void validateControlChars(const std::string& text, const std::string& field) {
    for (std::size_t i = 0; i < text.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if (c < 0x20) {
            throw std::invalid_argument(
                field + " содержит недопустимые управляющие символы");
        }
    }
}
}

std::string Expense::normalizeCategory(const std::string& raw) {
    return collapseSpaces(raw);
}

Expense::Expense(std::size_t id, const Date& date, std::string category,
                 Money amount, std::string comment)
    : id_(id), date_(date), category_(normalizeCategory(category)),
      amount_(amount), comment_(trim(comment)) {
    if (id_ == 0) {
        throw std::invalid_argument(
            "Идентификатор расхода должен быть положительным");
    }
    if (amount_ <= 0) {
        throw std::invalid_argument("Сумма расхода должна быть положительной");
    }
    if (category_.empty()) {
        throw std::invalid_argument("Категория не может быть пустой");
    }
    validateControlChars(category_, "Категория");
    validateControlChars(comment_, "Комментарий");
}
