#pragma once
#include "Date.h"
#include "Money.h"
#include <cstddef>
#include <string>

// Одна запись о расходе. Объект неизменяем: редактирование выполняется
// заменой записи с тем же идентификатором в ExpenseTracker.
class Expense {
public:
    Expense(std::size_t id, const Date& date, std::string category,
            Money amount, std::string comment);

    std::size_t id() const { return id_; }
    const Date& date() const { return date_; }
    const std::string& category() const { return category_; }
    Money amount() const { return amount_; }
    const std::string& comment() const { return comment_; }

private:
    std::size_t id_;
    Date date_;
    std::string category_;
    Money amount_;
    std::string comment_;

    static std::string normalizeCategory(const std::string& raw);
};
