#include "ConsoleUI.h"
#include "ExpenseTracker.h"
#include "Storage.h"
#include <cstdio>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    const std::string dataPath = "data/expenses.csv";

    try {
        FileRepository repository(dataPath);
        ExpenseTracker tracker;

        try {
            const std::vector<Expense> loaded = repository.load();
            for (std::size_t i = 0; i < loaded.size(); ++i) {
                tracker.add(loaded[i]);
            }
        } catch (const std::exception& error) {
            std::cerr << "Не удалось загрузить данные: "
                      << error.what() << "\n";

            const std::string backupPath = dataPath + ".bad";
            (void)std::remove(backupPath.c_str());
            if (std::rename(dataPath.c_str(), backupPath.c_str()) == 0) {
                std::cerr << "Повреждённый файл сохранён как "
                          << backupPath << ".\n";
            }
            std::cerr << "Программа начнёт с пустого списка.\n";
            tracker = ExpenseTracker();
        }

        ConsoleUI ui(tracker, repository);
        return ui.run();
    } catch (const std::exception& error) {
        std::cerr << "Критическая ошибка: " << error.what() << "\n";
        return 1;
    }
}
