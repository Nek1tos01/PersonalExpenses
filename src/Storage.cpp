#include "Storage.h"
#include <cstdio>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#endif

namespace {
void ensureParentDirectory(const std::string& path) {
    const std::string::size_type position = path.find_last_of("/\\");
    if (position == std::string::npos || position == 0) {
        return;
    }
    const std::string directory = path.substr(0, position);
#ifdef _WIN32
    (void)_mkdir(directory.c_str());
#else
    (void)mkdir(directory.c_str(), 0755);
#endif
}

long long parseKopecks(const std::string& text) {
    if (text.empty()) {
        throw std::invalid_argument("Сумма не указана");
    }
    long long value = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c < '0' || c > '9') {
            throw std::invalid_argument(
                "Сумма должна быть целым числом копеек");
        }
        const int digit = c - '0';
        if (value > (std::numeric_limits<long long>::max() - digit) / 10) {
            throw std::overflow_error("Сумма слишком велика");
        }
        value = value * 10 + digit;
    }
    return value;
}

std::size_t parseId(const std::string& text) {
    if (text.empty()) {
        throw std::invalid_argument("Идентификатор не указан");
    }
    std::size_t value = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c < '0' || c > '9') {
            throw std::invalid_argument(
                "Идентификатор должен быть целым числом");
        }
        const std::size_t digit = static_cast<std::size_t>(c - '0');
        if (value > (std::numeric_limits<std::size_t>::max() - digit) / 10) {
            throw std::overflow_error("Идентификатор слишком велик");
        }
        value = value * 10 + digit;
    }
    return value;
}
}

FileRepository::FileRepository(std::string path)
    : path_(std::move(path)) {
    if (path_.empty()) {
        throw std::invalid_argument("Путь к файлу данных не может быть пустым");
    }
}

std::vector<Expense> FileRepository::load() {
    std::ifstream input(path_.c_str(), std::ios::binary);
    if (!input) {
        return std::vector<Expense>();
    }

    std::vector<Expense> result;
    std::string line;
    std::size_t lineNumber = 0;
    bool versionSeen = false;
    bool headerSeen = false;

    while (std::getline(input, line)) {
        ++lineNumber;
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }
        if (lineNumber == 1) {
            static const char bom[] = "\xEF\xBB\xBF";
            if (line.size() >= 3 && line.compare(0, 3, bom) == 0) {
                line.erase(0, 3);
            }
        }
        if (line.empty()) {
            continue;
        }
        if (line[0] == '#') {
            if (line == "# v1") {
                versionSeen = true;
            }
            continue;
        }
        if (!headerSeen) {
            if (line != "id,date,category,amount,comment") {
                std::ostringstream message;
                message << "Строка " << lineNumber
                        << ": ожидался заголовок "
                           "id,date,category,amount,comment";
                throw std::runtime_error(message.str());
            }
            headerSeen = true;
            continue;
        }

        try {
            const std::vector<std::string> fields = splitCsvLine(line);
            if (fields.size() != 5) {
                throw std::runtime_error("ожидалось 5 полей");
            }
            const std::size_t id = parseId(fields[0]);
            const Date date = Date::parse(fields[1]);
            const Money amount = parseKopecks(fields[3]);
            result.push_back(Expense(id, date, fields[2], amount, fields[4]));
        } catch (const std::exception& error) {
            std::ostringstream message;
            message << "Строка " << lineNumber << ": " << error.what();
            throw std::runtime_error(message.str());
        }
    }

    if (!result.empty() && !versionSeen) {
        throw std::runtime_error(
            "В файле отсутствует заголовок версии # v1");
    }
    return result;
}

void FileRepository::save(const std::vector<Expense>& expenses) {
    ensureParentDirectory(path_);

    const std::string temporary = path_ + ".tmp";
    std::ofstream output(temporary.c_str(),
                         std::ios::binary | std::ios::trunc);
    if (!output) {
        throw std::runtime_error(
            "Не удалось открыть файл для записи: " + temporary);
    }

    output << "# v1\n";
    output << "id,date,category,amount,comment\n";
    for (std::size_t i = 0; i < expenses.size(); ++i) {
        const Expense& expense = expenses[i];
        output << expense.id() << ','
               << expense.date().toString() << ','
               << escapeField(expense.category()) << ','
               << expense.amount() << ','
               << escapeField(expense.comment()) << '\n';
    }
    output.flush();
    if (!output) {
        output.close();
        (void)std::remove(temporary.c_str());
        throw std::runtime_error("Ошибка записи файла: " + temporary);
    }
    output.close();

#ifdef _WIN32
    // MoveFileEx заменяет существующий файл без промежуточного удаления.
    if (!MoveFileExA(temporary.c_str(), path_.c_str(),
                     MOVEFILE_REPLACE_EXISTING)) {
        throw std::runtime_error(
            "Не удалось заменить файл данных: " + path_);
    }
#else
    if (std::rename(temporary.c_str(), path_.c_str()) != 0) {
        throw std::runtime_error(
            "Не удалось заменить файл данных: " + path_);
    }
#endif
}

std::string FileRepository::escapeField(const std::string& value) {
    if (value.find_first_of(",\"\n\r") == std::string::npos) {
        return value;
    }
    std::string result = "\"";
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '"') {
            result += "\"\"";
        } else {
            result += value[i];
        }
    }
    result += '"';
    return result;
}

std::vector<std::string> FileRepository::splitCsvLine(
    const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool quoted = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (quoted) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current += '"';
                    ++i;
                } else {
                    quoted = false;
                }
            } else {
                current += c;
            }
        } else if (c == '"') {
            if (!current.empty()) {
                throw std::runtime_error("кавычка внутри поля");
            }
            quoted = true;
        } else if (c == ',') {
            fields.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }

    if (quoted) {
        throw std::runtime_error("незакрытая кавычка");
    }
    fields.push_back(current);
    return fields;
}

std::vector<Expense> MemoryRepository::load() {
    return data_;
}

void MemoryRepository::save(const std::vector<Expense>& expenses) {
    data_ = expenses;
}
