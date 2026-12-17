#include "ExpenseTracker.h"
#include <algorithm>
#include <limits>
#include <map>
#include <stdexcept>
#include <unordered_set>
#include <utility>

ExpenseTracker::ExpenseTracker(std::vector<Expense> expenses)
    : expenses_(std::move(expenses)), total_(sum(expenses_)) {
    // При загрузке проверяем ID за один проход по коллекции.
    std::unordered_set<std::size_t> ids;
    ids.reserve(expenses_.size());
    for (const Expense& expense : expenses_) {
        if (!ids.insert(expense.id()).second) {
            throw std::invalid_argument(
                "Расход с таким идентификатором уже существует");
        }
    }
}

// Перемещённый журнал остаётся пустым, его сумма равна нулю.
ExpenseTracker::ExpenseTracker(ExpenseTracker&& other) noexcept {
    swap(other);
}

ExpenseTracker& ExpenseTracker::operator=(ExpenseTracker other) noexcept {
    swap(other);
    return *this;
}

void ExpenseTracker::swap(ExpenseTracker& other) noexcept {
    expenses_.swap(other.expenses_);
    std::swap(total_, other.total_);
}

void ExpenseTracker::checkOverflow(Money delta) const {
    if (delta > 0 &&
        total_ > std::numeric_limits<Money>::max() - delta) {
        throw std::overflow_error("Общая сумма расходов слишком велика");
    }
}

void ExpenseTracker::add(const Expense& expense) {
    if (find(expense.id()) != nullptr) {
        throw std::invalid_argument(
            "Расход с таким идентификатором уже существует");
    }
    checkOverflow(expense.amount());
    expenses_.push_back(expense);
    total_ += expense.amount();
}

bool ExpenseTracker::remove(std::size_t id) {
    for (std::size_t i = 0; i < expenses_.size(); ++i) {
        if (expenses_[i].id() == id) {
            total_ -= expenses_[i].amount();
            expenses_.erase(
                expenses_.begin() + static_cast<std::ptrdiff_t>(i));
            return true;
        }
    }
    return false;
}

bool ExpenseTracker::update(const Expense& expense) {
    for (std::size_t i = 0; i < expenses_.size(); ++i) {
        if (expenses_[i].id() == expense.id()) {
            const Money delta = expense.amount() - expenses_[i].amount();
            checkOverflow(delta);
            Expense replacement(expense);
            expenses_[i] = std::move(replacement);
            total_ += delta;
            return true;
        }
    }
    return false;
}

const Expense* ExpenseTracker::find(std::size_t id) const {
    for (std::size_t i = 0; i < expenses_.size(); ++i) {
        if (expenses_[i].id() == id) {
            return &expenses_[i];
        }
    }
    return nullptr;
}

std::size_t ExpenseTracker::nextId() const {
    std::size_t maximum = 0;
    for (std::size_t i = 0; i < expenses_.size(); ++i) {
        if (expenses_[i].id() > maximum) {
            maximum = expenses_[i].id();
        }
    }
    if (maximum == std::numeric_limits<std::size_t>::max()) {
        throw std::overflow_error("Идентификаторы расходов исчерпаны");
    }
    return maximum + 1;
}

Money ExpenseTracker::sum(const std::vector<Expense>& expenses) {
    Money result = 0;
    for (std::size_t i = 0; i < expenses.size(); ++i) {
        if (expenses[i].amount() >
            std::numeric_limits<Money>::max() - result) {
            throw std::overflow_error("Сумма расходов слишком велика");
        }
        result += expenses[i].amount();
    }
    return result;
}

std::vector<Expense> ExpenseTracker::byPeriod(
    const Date& from, const Date& to) const {
    if (to < from) {
        throw std::invalid_argument("Начало периода позже его конца");
    }

    std::vector<Expense> result;
    for (std::size_t i = 0; i < expenses_.size(); ++i) {
        const Date& date = expenses_[i].date();
        if (!(date < from) && !(to < date)) {
            result.push_back(expenses_[i]);
        }
    }
    return result;
}

std::vector<CategoryTotal> ExpenseTracker::byCategory() const {
    return byCategory(expenses_);
}

std::vector<CategoryTotal> ExpenseTracker::byCategory(
    const std::vector<Expense>& subset) const {
    const Money subsetTotal = sum(subset);

    std::map<std::string, Money> amounts;
    for (std::size_t i = 0; i < subset.size(); ++i) {
        amounts[subset[i].category()] += subset[i].amount();
    }

    std::vector<CategoryTotal> result;
    for (std::map<std::string, Money>::const_iterator it = amounts.begin();
         it != amounts.end(); ++it) {
        CategoryTotal item;
        item.category = it->first;
        item.amount = it->second;
        item.share = subsetTotal == 0
            ? 0.0
            : 100.0 * static_cast<double>(it->second) /
                  static_cast<double>(subsetTotal);
        result.push_back(item);
    }

    std::sort(result.begin(), result.end(),
              [](const CategoryTotal& left, const CategoryTotal& right) {
                  if (left.amount != right.amount) {
                      return left.amount > right.amount;
                  }
                  return left.category < right.category;
              });
    return result;
}
