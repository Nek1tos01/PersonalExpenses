#include "ConsoleUI.h"
#include "ExpenseTracker.h"
#include "Storage.h"
#include <exception>
#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    const std::string dataPath = "data/expenses.csv";

    FileRepository repository(dataPath);
    ExpenseTracker tracker;
    try {
        ExpenseTracker loaded(repository.load());
        tracker.swap(loaded);
    } catch (const MissingDataFile&) {
        // Новый журнал будет создан при первом успешном сохранении.
    } catch (const std::exception& error) {
        std::cerr << "Не удалось загрузить данные: " << error.what() << "\n"
                  << "Программа завершена. Файл данных оставлен без изменений.\n";
        return 1;
    }

    ConsoleUI ui(tracker, repository);
    return ui.run();
}
