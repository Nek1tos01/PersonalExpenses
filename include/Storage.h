#pragma once
#include "Expense.h"
#include <string>
#include <stdexcept>
#include <vector>

// Абстрактное хранилище расходов. Позволяет подменить файл
// на память в тестах, не меняя остальной код.
class IExpenseRepository {
public:
    virtual ~IExpenseRepository() {}
    virtual std::vector<Expense> load() = 0;
    // При ошибке сохранения ранее записанные данные остаются доступны.
    virtual void save(const std::vector<Expense>& expenses) = 0;
};

// Только при первом запуске отсутствие журнала означает пустой список.
class MissingDataFile : public std::runtime_error {
public:
    explicit MissingDataFile(const std::string& path)
        : std::runtime_error("Файл данных не найден: " + path) {}
};

// Хранит расходы в CSV-файле и пишет его атомарно через временный файл.
class FileRepository : public IExpenseRepository {
public:
    explicit FileRepository(std::string path);

    std::vector<Expense> load() override;
    void save(const std::vector<Expense>& expenses) override;

private:
    std::string path_;

    static std::string escapeField(const std::string& value);
    static std::vector<std::string> splitCsvLine(const std::string& line);
};

// Хранилище в памяти: используется в тестах и как замена файла.
class MemoryRepository : public IExpenseRepository {
public:
    std::vector<Expense> load() override;
    void save(const std::vector<Expense>& expenses) override;

private:
    std::vector<Expense> data_;
};
