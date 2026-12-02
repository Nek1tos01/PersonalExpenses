#include "Storage.h"
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

#ifdef _WIN32
#include <direct.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/stat.h>
#endif

namespace {
bool fileExists(const std::string& path) {
#ifdef _WIN32
    const DWORD attributes = GetFileAttributesA(path.c_str());
    if (attributes != INVALID_FILE_ATTRIBUTES) {
        if ((attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            return true;
        }
    } else {
        const DWORD error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND) {
            return false;
        }
        if (error == ERROR_PATH_NOT_FOUND) {
            const std::string::size_type separator = path.find_last_of("/\\");
            if (separator != std::string::npos) {
                const DWORD parent = GetFileAttributesA(
                    path.substr(0, separator).c_str());
                if (parent != INVALID_FILE_ATTRIBUTES &&
                    (parent & FILE_ATTRIBUTE_DIRECTORY) == 0) {
                    throw std::runtime_error(
                        "Родительский путь не является каталогом: " + path);
                }
            }
            return false;
        }
        throw std::runtime_error("Не удалось получить доступ к файлу: " + path);
    }
#else
    struct stat status;
    if (lstat(path.c_str(), &status) == 0) {
        if (S_ISREG(status.st_mode)) {
            return true;
        }
    } else {
        if (errno == ENOENT) {
            return false;
        }
        throw std::runtime_error("Не удалось получить доступ к файлу: " + path);
    }
#endif
    throw std::runtime_error("Путь не является обычным файлом: " + path);
}

void stripCarriageReturn(std::string& line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
}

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
    if (!fileExists(path_)) {
        return std::vector<Expense>();
    }
    std::ifstream input(path_.c_str(), std::ios::binary);
    if (!input) {
        throw std::runtime_error("Не удалось открыть файл для чтения: " + path_);
    }

    std::string line;
    if (!std::getline(input, line)) {
        throw std::runtime_error("Не удалось прочитать строку версии CSV: " + path_);
    }
    stripCarriageReturn(line);
    if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
        line.erase(0, 3);
    }
    if (line != "# v1") {
        throw std::runtime_error("Строка 1: ожидалась версия CSV # v1");
    }
    if (!std::getline(input, line)) {
        throw std::runtime_error("Не удалось прочитать заголовок CSV: " + path_);
    }
    stripCarriageReturn(line);
    if (line != "id,date,category,amount,comment") {
        throw std::runtime_error(
            "Строка 2: ожидался заголовок id,date,category,amount,comment");
    }

    std::vector<Expense> result;
    std::size_t lineNumber = 2;
    while (std::getline(input, line)) {
        ++lineNumber;
        stripCarriageReturn(line);
        if (line.empty()) {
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
    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Ошибка чтения файла: " + path_);
    }
    return result;
}

void FileRepository::save(const std::vector<Expense>& expenses) {
    ensureParentDirectory(path_);
    const std::string temporary = path_ + ".tmp";
    if (fileExists(temporary)) {
        throw std::runtime_error(
            "Временный файл уже существует. Проверьте его содержимое: " + temporary);
    }

    std::ofstream output(temporary.c_str(),
                         std::ios::binary | std::ios::trunc);
    if (!output) {
        throw std::runtime_error(
            "Не удалось открыть временный файл для записи: " + temporary);
    }

    try {
        output << "# v1\n";
        output << "id,date,category,amount,comment\n";
        for (const Expense& expense : expenses) {
            output << expense.id() << ','
                   << expense.date().toString() << ','
                   << escapeField(expense.category()) << ','
                   << expense.amount() << ','
                   << escapeField(expense.comment()) << '\n';
        }
        output.close();
        if (!output) {
            throw std::runtime_error("Ошибка записи файла: " + temporary);
        }

        // Заменяем основной файл только после успешного закрытия временного.
#ifdef _WIN32
        if (!MoveFileExA(temporary.c_str(), path_.c_str(),
                         MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
#else
        if (std::rename(temporary.c_str(), path_.c_str()) != 0) {
#endif
            throw std::runtime_error("Не удалось заменить файл данных: " + path_);
        }
    } catch (...) {
        if (output.is_open()) {
            output.close();
        }
        (void)std::remove(temporary.c_str());
        throw;
    }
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
    bool closedQuote = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (quoted) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current += '"';
                    ++i;
                } else {
                    quoted = false;
                    closedQuote = true;
                }
            } else {
                current += c;
            }
        } else if (c == ',') {
            fields.push_back(current);
            current.clear();
            closedQuote = false;
        } else if (closedQuote) {
            throw std::runtime_error("ожидалась запятая после закрывающей кавычки");
        } else if (c == '"') {
            if (!current.empty()) {
                throw std::runtime_error("кавычка внутри поля");
            }
            quoted = true;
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
    std::vector<Expense> replacement(expenses);
    data_.swap(replacement);
}
