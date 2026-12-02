#include "ConsoleUI.h"
#include "Money.h"
#include "Text.h"
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>

namespace {
std::string numberToString(std::size_t value) {
    std::ostringstream output;
    output << value;
    return output.str();
}

bool isYes(const std::string& answer) {
    return answer == "д" || answer == "да" ||
           answer == "y" || answer == "yes" ||
           answer == "Д" || answer == "ДА" ||
           answer == "Y" || answer == "YES";
}
}

ConsoleUI::ConsoleUI(ExpenseTracker& tracker, IExpenseRepository& repository)
    : tracker_(tracker), repository_(repository) {
}

int ConsoleUI::run() {
    while (true) {
        printMenu();

        std::string choice;
        try {
            choice = readLine("Выбор: ");
        } catch (const std::exception&) {
            return 0;
        }

        try {
            if (choice == "1") {
                handleAdd();
            } else if (choice == "2") {
                handleList();
            } else if (choice == "3") {
                handleEdit();
            } else if (choice == "4") {
                handleRemove();
            } else if (choice == "5") {
                handleCategoryReport();
            } else if (choice == "6") {
                handlePeriodReport();
            } else if (choice == "7") {
                handleSave();
            } else if (choice == "8") {
                handleLoad();
            } else if (choice == "0") {
                std::cout << "До встречи.\n";
                return 0;
            } else {
                std::cout << "Нет такого пункта меню.\n";
            }
        } catch (const std::exception& error) {
            std::cout << "Ошибка: " << error.what() << "\n";
            if (!std::cin) {
                return 0;
            }
        }
    }
}

void ConsoleUI::printMenu() const {
    std::cout << "\n=== Учёт личных расходов ===\n"
              << "1. Добавить расход\n"
              << "2. Показать все расходы\n"
              << "3. Редактировать расход\n"
              << "4. Удалить расход\n"
              << "5. Итоги по категориям\n"
              << "6. Отчёт за период\n"
              << "7. Сохранить в файл\n"
              << "8. Загрузить из файла\n"
              << "0. Выход\n";
}

void ConsoleUI::handleAdd() {
    const Date date = readDate("Дата (ГГГГ-ММ-ДД или ДД.ММ.ГГГГ): ");
    const std::string category = readLine("Категория: ");
    const Money amount = readAmount("Сумма: ");
    const std::string comment = readLine("Комментарий (можно пусто): ");

    tracker_.add(Expense(tracker_.nextId(), date, category, amount, comment));
    persist();
    std::cout << "Расход добавлен. Всего: "
              << formatRubles(tracker_.total()) << "\n";
}

void ConsoleUI::handleEdit() {
    const std::size_t id = readId("ID расхода (0 — отмена): ");
    if (id == 0) {
        return;
    }

    const Expense* current = tracker_.find(id);
    if (current == nullptr) {
        std::cout << "Расход с таким ID не найден.\n";
        return;
    }

    std::cout << "Текущая запись: " << current->date().toString()
              << " | " << current->category()
              << " | " << formatRubles(current->amount())
              << " | " << current->comment() << "\n";

    const Date date = readDate("Новая дата: ");
    const std::string category = readLine("Новая категория: ");
    const Money amount = readAmount("Новая сумма: ");
    const std::string comment = readLine("Новый комментарий: ");

    if (!tracker_.update(Expense(id, date, category, amount, comment))) {
        std::cout << "Не удалось обновить запись.\n";
        return;
    }
    persist();
    std::cout << "Запись обновлена.\n";
}

void ConsoleUI::handleRemove() {
    const std::size_t id = readId("ID расхода (0 — отмена): ");
    if (id == 0) {
        return;
    }

    const Expense* current = tracker_.find(id);
    if (current == nullptr) {
        std::cout << "Расход с таким ID не найден.\n";
        return;
    }

    std::cout << "Удалить: " << current->date().toString()
              << " | " << current->category()
              << " | " << formatRubles(current->amount())
              << " | " << current->comment() << "?\n";
    if (!confirm("Подтвердите удаление (д/н): ")) {
        std::cout << "Удаление отменено.\n";
        return;
    }

    tracker_.remove(id);
    persist();
    std::cout << "Расход удалён.\n";
}

void ConsoleUI::handleList() {
    printExpenses(tracker_.expenses());
}

void ConsoleUI::handleCategoryReport() {
    const std::unique_ptr<Report> report = ReportFactory::category(tracker_);
    printReport(*report);
}

void ConsoleUI::handlePeriodReport() {
    const Date from = readDate("Начало периода: ");
    const Date to = readDate("Конец периода: ");
    const std::unique_ptr<Report> report =
        ReportFactory::period(tracker_, from, to);
    printReport(*report);
}

void ConsoleUI::handleSave() {
    try {
        repository_.save(tracker_.expenses());
        std::cout << "Данные сохранены.\n";
    } catch (const std::exception& error) {
        std::cout << "Ошибка сохранения: " << error.what() << "\n";
    }
}

void ConsoleUI::handleLoad() {
    if (!tracker_.expenses().empty() &&
        !confirm("Текущие данные будут заменены. Продолжить? (д/н): ")) {
        return;
    }

    const std::vector<Expense> loaded = repository_.load();
    ExpenseTracker replacement;
    for (std::size_t i = 0; i < loaded.size(); ++i) {
        replacement.add(loaded[i]);
    }
    tracker_ = replacement;
    std::cout << "Загружено записей: "
              << tracker_.expenses().size() << ".\n";
}

void ConsoleUI::printReport(const Report& report) const {
    std::cout << "\n" << report.title() << "\n";
    const std::vector<std::string> lines = report.lines();
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::cout << lines[i] << "\n";
    }
    std::cout << "\n";
}

void ConsoleUI::printExpenses(const std::vector<Expense>& expenses) const {
    if (expenses.empty()) {
        std::cout << "Расходов пока нет.\n";
        return;
    }

    std::cout << fitWidth("ID", 4) << " | "
              << fitWidth("Дата", 10) << " | "
              << fitWidth("Категория", 18) << " | "
              << fitWidth("Сумма", 18) << " | "
              << "Комментарий\n";
    std::cout << std::string(92, '-') << "\n";

    for (std::size_t i = 0; i < expenses.size(); ++i) {
        const Expense& expense = expenses[i];
        std::cout << fitWidth(numberToString(expense.id()), 4) << " | "
                  << fitWidth(expense.date().toString(), 10) << " | "
                  << fitWidth(expense.category(), 18) << " | "
                  << fitWidth(formatRubles(expense.amount()), 18) << " | "
                  << expense.comment() << "\n";
    }
}

std::string ConsoleUI::readLine(const std::string& prompt) const {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw std::runtime_error("Поток ввода закрыт");
    }
    return trim(line);
}

Money ConsoleUI::readAmount(const std::string& prompt) const {
    while (true) {
        try {
            return parseMoney(readLine(prompt));
        } catch (const std::invalid_argument& error) {
            std::cout << "Ошибка: " << error.what() << "\n";
        } catch (const std::overflow_error& error) {
            std::cout << "Ошибка: " << error.what() << "\n";
        }
    }
}

Date ConsoleUI::readDate(const std::string& prompt) const {
    while (true) {
        try {
            return Date::parse(readLine(prompt));
        } catch (const std::invalid_argument& error) {
            std::cout << "Ошибка: " << error.what() << "\n";
        }
    }
}

std::size_t ConsoleUI::readId(const std::string& prompt) const {
    while (true) {
        const std::string text = readLine(prompt);
        if (text.empty()) {
            std::cout << "Введите идентификатор.\n";
            continue;
        }

        bool valid = true;
        std::size_t value = 0;
        for (std::size_t i = 0; i < text.size(); ++i) {
            const char c = text[i];
            if (c < '0' || c > '9') {
                valid = false;
                break;
            }
            const std::size_t digit = static_cast<std::size_t>(c - '0');
            if (value >
                (std::numeric_limits<std::size_t>::max() - digit) / 10) {
                valid = false;
                break;
            }
            value = value * 10 + digit;
        }

        if (!valid) {
            std::cout << "Идентификатор должен быть целым числом.\n";
            continue;
        }
        return value;
    }
}

bool ConsoleUI::confirm(const std::string& question) const {
    return isYes(readLine(question));
}

void ConsoleUI::persist() const {
    try {
        repository_.save(tracker_.expenses());
    } catch (const std::exception& error) {
        std::cout << "Не удалось сохранить данные: "
                  << error.what() << "\n";
    }
}
