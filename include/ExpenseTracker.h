#pragma once
#include "Expense.h"
#include <cstddef>
#include <string>
#include <vector>

struct CategoryTotal {
    std::string category;
    Money amount;
    double share;   // доля в процентах, 0..100
};

// Хранит расходы и поддерживает инвариант total_,
// поэтому total() работает за O(1).
class ExpenseTracker {
public:
    ExpenseTracker() = default;
    explicit ExpenseTracker(std::vector<Expense> expenses);
    ExpenseTracker(const ExpenseTracker&) = default;
    ExpenseTracker(ExpenseTracker&& other) noexcept;
    ExpenseTracker& operator=(ExpenseTracker other) noexcept;
    void swap(ExpenseTracker& other) noexcept;

    void add(const Expense& expense);
    bool remove(std::size_t id);
    bool update(const Expense& expense);

    const Expense* find(std::size_t id) const;
    std::size_t nextId() const;

    const std::vector<Expense>& expenses() const { return expenses_; }
    Money total() const { return total_; }

    static Money sum(const std::vector<Expense>& expenses);

    // Границы периода включаются в выборку.
    std::vector<Expense> byPeriod(const Date& from, const Date& to) const;

    std::vector<CategoryTotal> byCategory() const;
    std::vector<CategoryTotal> byCategory(
        const std::vector<Expense>& subset) const;

private:
    std::vector<Expense> expenses_;
    Money total_ = 0;

    void checkOverflow(Money delta) const;
};
