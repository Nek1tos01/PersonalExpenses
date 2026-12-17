#include "ConsoleUI.h"
#include "Money.h"
#include "Text.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>

namespace {
struct EndOfInput {};

std::string numberToString(std::size_t value) {
    std::ostringstream output;
    output << value;
    return output.str();
}

std::string normalizeAnswer(std::string text) {
    for (char& ch : text) {
        if (ch >= 'A' && ch <= 'Z') {
            ch = static_cast<char>(ch - 'A' + 'a');
        }
    }
    // Для русских ответов достаточно букв Д, А, Н, Е и Т.
    const std::string upper = "ДАНЕТ";
    const std::string lower = "данет";
    for (std::size_t i = 0; i < upper.size(); i += 2) {
        const std::string letter = upper.substr(i, 2);
        std::size_t pos = 0;
        while ((pos = text.find(letter, pos)) != std::string::npos) {
            text.replace(pos, 2, lower.substr(i, 2));
            pos += 2;
        }
    }
    return text;
}
}

ConsoleUI::ConsoleUI(ExpenseTracker& tracker, IExpenseRepository& repository)
    : tracker_(tracker), repository_(repository) {
}

int ConsoleUI::run() {
    while (true) {
        printMenu();

        try {
            const std::string choice = readLine("Выбор: ");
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
            } else if (choice == "9") {
                const Date target = readDate("Любая дата прогнозируемого месяца: ");
                printReport(*ReportFactory::forecast(tracker_, target));
            } else if (choice == "0") {
                std::cout << "До встречи.\n";
                return 0;
            } else {
                std::cout << "Нет такого пункта меню.\n";
            }
        } catch (const EndOfInput&) {
            std::cout << "\nВвод завершён.\n";
            return 0;
        } catch (const std::exception& error) {
            std::cout << "Ошибка: " << error.what() << "\n";
            if (!std::cin) {
                return 1;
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
              << "9. Прогноз расходов на месяц\n"
              << "0. Выход\n";
}

void ConsoleUI::handleAdd() {
    const Date date = readDate("Дата (ГГГГ-ММ-ДД или ДД.ММ.ГГГГ): ");
    const std::string category = readCategory("Категория: ");
    const Money amount = readAmount("Сумма: ");
    const std::string comment = readLine("Комментарий (можно пусто): ");

    ExpenseTracker candidate = tracker_;
    candidate.add(Expense(candidate.nextId(), date, category, amount, comment));
    commit(candidate);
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
    const std::string category = readCategory("Новая категория: ");
    const Money amount = readAmount("Новая сумма: ");
    const std::string comment = readLine("Новый комментарий: ");

    ExpenseTracker candidate = tracker_;
    candidate.update(Expense(id, date, category, amount, comment));
    commit(candidate);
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

    ExpenseTracker candidate = tracker_;
    candidate.remove(id);
    commit(candidate);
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

    try {
        ExpenseTracker replacement(repository_.load());
        tracker_.swap(replacement);
    } catch (const MissingDataFile& error) {
        std::cout << error.what() << ". Текущие записи сохранены в памяти.\n"
                  << "Чтобы записать их в файл, выберите пункт 7.\n";
        return;
    }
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

    std::size_t idWidth = 4;
    std::size_t categoryWidth = utf8Length("Категория");
    std::size_t amountWidth = utf8Length("Сумма");
    for (const Expense& expense : expenses) {
        idWidth = std::max(idWidth, numberToString(expense.id()).size());
        categoryWidth = std::max(categoryWidth, utf8Length(expense.category()));
        amountWidth = std::max(amountWidth, utf8Length(formatRubles(expense.amount())));
    }

    std::cout << fitWidth("ID", idWidth) << " | "
              << fitWidth("Дата", 10) << " | "
              << fitWidth("Категория", categoryWidth) << " | "
              << fitWidth("Сумма", amountWidth) << " | Комментарий\n";
    for (const Expense& expense : expenses) {
        std::cout << fitWidth(numberToString(expense.id()), idWidth) << " | "
                  << expense.date().toString() << " | "
                  << fitWidth(expense.category(), categoryWidth) << " | "
                  << fitWidth(formatRubles(expense.amount()), amountWidth) << " | "
                  << expense.comment() << "\n";
    }
}

std::string ConsoleUI::readLine(const std::string& prompt) const {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        if (std::cin.eof() && !std::cin.bad()) {
            throw EndOfInput();
        }
        throw std::runtime_error("Не удалось прочитать ввод");
    }
    return trim(line);
}

std::string ConsoleUI::readCategory(const std::string& prompt) const {
    while (true) {
        const std::string category = readLine(prompt);
        if (!category.empty()) {
            return category;
        }
        std::cout << "Категория не может быть пустой.\n";
    }
}

Money ConsoleUI::readAmount(const std::string& prompt) const {
    while (true) {
        try {
            const Money amount = parseMoney(readLine(prompt));
            if (amount <= 0) {
                throw std::invalid_argument("Сумма расхода должна быть положительной");
            }
            return amount;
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
    while (true) {
        const std::string answer = normalizeAnswer(readLine(question));
        if (answer == "д" || answer == "да" || answer == "y" || answer == "yes") {
            return true;
        }
        if (answer == "н" || answer == "нет" || answer == "n" || answer == "no") {
            return false;
        }
        std::cout << "Ответьте «да» или «нет».\n";
    }
}

void ConsoleUI::commit(ExpenseTracker& candidate) {
    try {
        repository_.save(candidate.expenses());
    } catch (const std::exception& error) {
        throw std::runtime_error(
            std::string("Не удалось сохранить данные. Изменение отменено. ") +
            error.what());
    }
    // После замены файла публикуем те же данные в памяти.
    tracker_.swap(candidate);
}
