#pragma once
#include "ExpenseTracker.h"
#include "Report.h"
#include "Storage.h"
#include <cstddef>
#include <string>
#include <vector>

// Консольное меню. Вся работа с пользователем сосредоточена здесь,
// чтобы ExpenseTracker и отчёты оставались независимыми от ввода-вывода.
class ConsoleUI {
public:
    ConsoleUI(ExpenseTracker& tracker, IExpenseRepository& repository);

    int run();

private:
    void printMenu() const;
    void handleAdd();
    void handleEdit();
    void handleRemove();
    void handleList();
    void handleCategoryReport();
    void handlePeriodReport();
    void handleSave();
    void handleLoad();

    void printReport(const Report& report) const;
    void printExpenses(const std::vector<Expense>& expenses) const;

    std::string readLine(const std::string& prompt) const;
    std::string readCategory(const std::string& prompt) const;
    Money readAmount(const std::string& prompt) const;
    Date readDate(const std::string& prompt) const;
    std::size_t readId(const std::string& prompt) const;
    bool confirm(const std::string& question) const;

    void commit(ExpenseTracker& candidate);

    ExpenseTracker& tracker_;
    IExpenseRepository& repository_;
};
