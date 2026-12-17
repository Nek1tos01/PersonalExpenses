#include "ConsoleUI.h"
#include <cerrno>
#include <sstream>
#include <utility>
#include "Date.h"
#include "Expense.h"
#include "ExpenseTracker.h"
#include "Money.h"
#include "Storage.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <direct.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Exception, typename Function>
void expectThrows(Function function, const std::string& message) {
    bool thrown = false;
    try {
        function();
    } catch (const Exception&) {
        thrown = true;
    } catch (...) {
        // Исключение другого типа тоже считается ошибкой проверки.
    }
    check(thrown, message);
}
}

void testDate() {
    check(Date(2024, 2, 29).toString() == "2024-02-29",
          "29 февраля високосного года");
    expectThrows<std::invalid_argument>(
        []() { (void)Date(2023, 2, 29); },
        "29 февраля невисокосного года отклоняется");
    expectThrows<std::invalid_argument>(
        []() { (void)Date(2026, 13, 1); },
        "Месяц 13 отклоняется");
    expectThrows<std::invalid_argument>(
        []() { (void)Date(2026, 4, 31); },
        "31 апреля отклоняется");

    check(Date::parse("17.11.2026") == Date(2026, 11, 17),
          "Формат ДД.ММ.ГГГГ");
    check(Date::parse("2026-11-17").toString() == "2026-11-17",
          "Формат ГГГГ-ММ-ДД");
    expectThrows<std::invalid_argument>(
        []() { (void)Date::parse("2026/11/17"); },
        "Неверный разделитель отклоняется");

    Date parsed(2000, 1, 1);
    check(!Date::tryParse("не дата", parsed),
          "tryParse возвращает false при ошибке");
    check(parsed == Date(2000, 1, 1),
          "tryParse не меняет дату при ошибке");

    check(Date(2026, 11, 17) < Date(2026, 11, 18),
          "Сравнение дат");
    check(Date(2026, 11, 17) <= Date(2026, 11, 17),
          "Нестрогое сравнение дат");
}

void testMoney() {
    check(parseMoney("1 234,56") == 123456, "Пробел и запятая");
    check(parseMoney("1234.56") == 123456, "Точка как разделитель");
    check(parseMoney("12") == 1200, "Целые рубли");
    check(parseMoney("0,01") == 1, "Одна копейка");
    check(parseMoney("-5") == -500, "Отрицательная сумма разбирается");
    check(parseMoney("1 234") == 123400, "Пробел как разделитель тысяч");

    expectThrows<std::invalid_argument>(
        []() { (void)parseMoney("12,345"); },
        "Три знака после разделителя отклоняются");
    expectThrows<std::invalid_argument>(
        []() { (void)parseMoney("abc"); },
        "Буквы отклоняются");
    expectThrows<std::invalid_argument>(
        []() { (void)parseMoney(""); },
        "Пустая строка отклоняется");
    expectThrows<std::invalid_argument>(
        []() { (void)parseMoney("1,2,3"); },
        "Два разделителя отклоняются");

    check(formatMoney(123456) == "1 234,56", "Формат суммы");
    check(formatMoney(1) == "0,01", "Формат копеек");
    check(formatMoney(-500) == "-5,00", "Формат отрицательной суммы");
    check(formatRubles(41550) == "415,50 руб.", "Формат с валютой");
}

void testExpenseValidation() {
    expectThrows<std::invalid_argument>(
        []() { (void)Expense(1, Date(2026, 11, 17), "   ", 100, ""); },
        "Пустая категория отклоняется");
    expectThrows<std::invalid_argument>(
        []() { (void)Expense(1, Date(2026, 11, 17), "Food", 0, ""); },
        "Нулевая сумма отклоняется");
    expectThrows<std::invalid_argument>(
        []() { (void)Expense(1, Date(2026, 11, 17), "Food", -100, ""); },
        "Отрицательная сумма отклоняется");
    expectThrows<std::invalid_argument>(
        []() { (void)Expense(0, Date(2026, 11, 17), "Food", 100, ""); },
        "Нулевой идентификатор отклоняется");
    expectThrows<std::invalid_argument>(
        []() { (void)Expense(1, Date(2026, 11, 17), "Food", 100, "a\nb"); },
        "Управляющий символ в комментарии отклоняется");

    const Expense normalized(
        1, Date(2026, 11, 17), "  Еда   и   дом  ", 100, "  обед  ");
    check(normalized.category() == "Еда и дом",
          "Категория нормализуется");
    check(normalized.comment() == "обед",
          "Комментарий обрезается по краям");
}

void testTrackerCrud() {
    ExpenseTracker tracker;
    check(tracker.total() == 0, "Пустой трекер имеет нулевую сумму");
    check(tracker.nextId() == 1, "Первый идентификатор равен 1");

    tracker.add(Expense(1, Date(2026, 11, 17), "Food", 25050, "Lunch"));
    tracker.add(Expense(2, Date(2026, 11, 17), "Transport", 4500, "Bus"));
    tracker.add(Expense(3, Date(2026, 11, 18), "Food", 12000, "Groceries"));

    check(tracker.expenses().size() == 3, "Записи добавляются");
    check(tracker.total() == 41550, "Общая сумма считается");
    check(tracker.find(2) != nullptr && tracker.find(2)->amount() == 4500,
          "Поиск по идентификатору");

    expectThrows<std::invalid_argument>(
        [&]() {
            tracker.add(Expense(2, Date(2026, 11, 17), "Other", 100, ""));
        },
        "Дубликат идентификатора отклоняется");

    check(tracker.update(
              Expense(2, Date(2026, 11, 19), "Transport", 5000, "Metro")),
          "Обновление существующей записи");
    check(tracker.total() == 42050, "Сумма после обновления");
    check(tracker.find(2) != nullptr &&
              tracker.find(2)->date() == Date(2026, 11, 19),
          "Дата обновилась");

    check(tracker.remove(2), "Удаление существующей записи");
    check(!tracker.remove(2), "Повторное удаление возвращает false");
    check(tracker.total() == 37050, "Сумма после удаления");
    check(tracker.nextId() == 4, "Следующий идентификатор после удаления");
}

void testTotalAndOverflow() {
    const Money maximum = std::numeric_limits<Money>::max();

    ExpenseTracker tracker;
    tracker.add(Expense(1, Date(2026, 11, 17), "Other", maximum, ""));
    expectThrows<std::overflow_error>(
        [&]() {
            tracker.add(Expense(2, Date(2026, 11, 17), "Other", 1, ""));
        },
        "Переполнение при добавлении отклоняется");
    check(tracker.expenses().size() == 1,
          "Переполнение не добавляет запись");

    ExpenseTracker updateTracker;
    updateTracker.add(Expense(1, Date(2026, 11, 17), "Other", 2, ""));
    updateTracker.add(Expense(2, Date(2026, 11, 17), "Other", 1, ""));
    expectThrows<std::overflow_error>(
        [&]() {
            updateTracker.update(
                Expense(1, Date(2026, 11, 17), "Other", maximum, ""));
        },
        "Переполнение при обновлении отклоняется");
    check(updateTracker.total() == 3,
          "Сумма не меняется после неудачного обновления");

    std::vector<Expense> huge;
    huge.push_back(Expense(1, Date(2026, 11, 17), "Other", maximum, ""));
    huge.push_back(Expense(2, Date(2026, 11, 17), "Other", 1, ""));
    expectThrows<std::overflow_error>(
        [&]() { (void)ExpenseTracker::sum(huge); },
        "Переполнение в sum отклоняется");
}

void testCategoryShares() {
    ExpenseTracker tracker;
    tracker.add(Expense(1, Date(2026, 11, 17), "Food", 37050, ""));
    tracker.add(Expense(2, Date(2026, 11, 17), "Transport", 4500, ""));

    const std::vector<CategoryTotal> totals = tracker.byCategory();
    check(totals.size() == 2, "Две категории");
    check(totals[0].category == "Food" && totals[0].amount == 37050,
          "Сортировка по убыванию суммы");
    check(totals[1].category == "Transport" && totals[1].amount == 4500,
          "Вторая категория");

    const double expected = 100.0 * 37050.0 / 41550.0;
    check(std::fabs(totals[0].share - expected) < 0.01,
          "Доля категории считается верно");

    double shareSum = 0.0;
    for (std::size_t i = 0; i < totals.size(); ++i) {
        shareSum += totals[i].share;
    }
    check(std::fabs(shareSum - 100.0) < 0.01,
          "Сумма долей равна 100%");
    check(ExpenseTracker().byCategory().empty(),
          "У пустого трекера нет категорий");
}

void testPeriodFilter() {
    ExpenseTracker tracker;
    tracker.add(Expense(1, Date(2026, 11, 17), "Food", 25050, ""));
    tracker.add(Expense(2, Date(2026, 11, 17), "Transport", 4500, ""));
    tracker.add(Expense(3, Date(2026, 11, 18), "Food", 12000, ""));

    check(tracker.byPeriod(Date(2026, 11, 17), Date(2026, 11, 17)).size() == 2,
          "Границы периода включаются");
    check(tracker.byPeriod(Date(2026, 11, 17), Date(2026, 11, 18)).size() == 3,
          "Весь период");
    check(tracker.byPeriod(Date(2026, 11, 19), Date(2026, 11, 20)).empty(),
          "Пустой период");

    expectThrows<std::invalid_argument>(
        [&]() {
            (void)tracker.byPeriod(Date(2026, 11, 18), Date(2026, 11, 17));
        },
        "Обратный период отклоняется");
}

namespace {
// Каталог принадлежит тесту только после успешного mkdir.
// При сбое оставляем файлы для диагностики.
class TestDirectory {
public:
    TestDirectory() {
        for (unsigned int i = 0; i < 10000; ++i) {
            std::ostringstream name;
            name << "expense-tests-" << i;
            path_ = name.str();
#ifdef _WIN32
            if (_mkdir(path_.c_str()) == 0) return;
#else
            if (mkdir(path_.c_str(), 0700) == 0) return;
#endif
            if (errno != EEXIST) break;
        }
        throw std::runtime_error("Не удалось создать каталог теста");
    }
    ~TestDirectory() {
#ifdef _WIN32
        (void)_rmdir(path_.c_str());
#else
        (void)rmdir(path_.c_str());
#endif
    }
    std::string file(const std::string& name) const { return path_ + "/" + name; }
private:
    std::string path_;
};
}

void testFileRoundTrip(const TestDirectory& dir) {
    const std::string path = dir.file("test_expenses.csv");
    FileRepository repository(path);
    expectThrows<MissingDataFile>([&]() { (void)repository.load(); },
                                  "Нет файла и пустой журнал различаются");

    ExpenseTracker tracker;
    tracker.add(Expense(1, Date(2026, 11, 17), "Питание", 25050,
                        "Обед, \"бизнес-ланч\""));
    tracker.add(Expense(2, Date(2026, 11, 18), "Транспорт", 4500, ""));
    repository.save(tracker.expenses());

    const std::vector<Expense> loaded = repository.load();
    check(loaded.size() == 2, "Загружено две записи");
    check(loaded[0].id() == 1 && loaded[0].amount() == 25050,
          "Поля первой записи");
    check(loaded[0].comment() == "Обед, \"бизнес-ланч\"",
          "Запятая и кавычки экранируются");
    check(loaded[1].date() == Date(2026, 11, 18) &&
              loaded[1].comment().empty(),
          "Пустой комментарий сохраняется");

    (void)std::remove(path.c_str());
}

void testCorruptFile(const TestDirectory& dir) {
    const std::string path = dir.file("test_corrupt.csv");
    {
        std::ofstream file(path.c_str(), std::ios::binary);
        file << "# v1\n"
             << "id,date,category,amount,comment\n"
             << "1,2026-13-01,Food,100,\n";
    }

    FileRepository repository(path);
    try {
        (void)repository.load();
        check(false, "Битая дата должна вызывать ошибку");
    } catch (const std::runtime_error& error) {
        check(std::string(error.what()).find("Строка 3") != std::string::npos,
              "Сообщение содержит номер строки");
    }
    (void)std::remove(path.c_str());

    const std::string noHeader = dir.file("test_no_header.csv");
    {
        std::ofstream file(noHeader.c_str(), std::ios::binary);
        file << "# v1\n1,2026-11-17,Food,100,\n";
    }
    FileRepository broken(noHeader);
    expectThrows<std::runtime_error>(
        [&]() { (void)broken.load(); },
        "Отсутствующий заголовок отклоняется");
    (void)std::remove(noHeader.c_str());
}

void testBulkLoad() {
    std::vector<Expense> rows;
    const Date date(2026, 11, 17);
    for (std::size_t id = 1; id <= 5000; ++id) {
        rows.push_back(Expense(id, date, "Test", 10, ""));
    }

    ExpenseTracker tracker(rows);
    check(tracker.total() == 50000 && tracker.nextId() == 5001,
          "Пакетная загрузка сохраняет итог и идентификаторы");
    std::vector<Expense> invalid(rows);
    invalid.push_back(rows[0]);
    expectThrows<std::invalid_argument>(
        [&]() { (void)ExpenseTracker(invalid); },
        "Пакетная загрузка отклоняет повторный идентификатор");
    tracker.swap(tracker);
    check(tracker.expenses().size() == 5000,
          "Обмен с собой сохраняет записи");
}

#ifdef _WIN32
void testFailedFileReplacement(const TestDirectory& dir) {
    const std::string path = dir.file("test_locked_expenses.csv");
    const std::string temporary = path + ".tmp";
    FileRepository repository(path);
    const Date date(2026, 11, 17);
    const std::vector<Expense> oldData(1, Expense(1, date, "Test", 100, ""));
    const std::vector<Expense> newData(1, Expense(1, date, "Test", 200, ""));
    repository.save(oldData);

    // Другой процесс может открыть файл без разрешения на замену.
    const HANDLE lock = CreateFileA(path.c_str(), GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    check(lock != INVALID_HANDLE_VALUE, "Не удалось заблокировать замену файла");
    bool failed = false;
    try {
        repository.save(newData);
    } catch (const std::runtime_error&) {
        failed = true;
    }
    CloseHandle(lock);

    check(failed, "Заблокированный CSV нельзя заменить");
    check(repository.load().at(0).amount() == 100,
          "После ошибки замены старый CSV читается");
    check(!std::ifstream(temporary.c_str()).is_open(),
          "Неудачная замена убирает созданный временный файл");
    repository.save(newData);
    check(repository.load().at(0).amount() == 200,
          "После снятия блокировки сохранение снова возможно");
    (void)std::remove(path.c_str());
}
#endif

void testMemoryRepository() {
    MemoryRepository repository;
    std::vector<Expense> data;
    data.push_back(Expense(1, Date(2026, 11, 17), "Food", 100, ""));
    repository.save(data);

    const std::vector<Expense> loaded = repository.load();
    check(loaded.size() == 1 && loaded[0].id() == 1,
          "MemoryRepository сохраняет и возвращает записи");
}

void testMoveAndCopy() {
    ExpenseTracker a;
    const Date day(2026, 1, 1);
    a.add(Expense(1, day, "A", 100, ""));
    ExpenseTracker b(std::move(a));
    check(a.expenses().empty() && a.total() == 0 && b.total() == 100,
          "Инвариант после перемещения");
    a.add(Expense(2, day, "B", 50, ""));
    check(a.total() == 50, "Повторное использование трекера");
    a = std::move(b);
    check(a.total() == 100 && a.find(1) && b.total() == 0 && b.expenses().empty(),
          "Перемещающее присваивание");
    b = a;
    a.remove(1);
    check(b.total() == 100 && b.find(1), "Копия независима");
}

void testInputRules() {
    check(parseMoney("1 234 567,89") == 123456789, "Группы тысяч");
    check(parseMoney("1\xC2\xA0" "234,56") == 123456, "Неразрывный пробел");
    for (const char* value : {"1 2,3 4", "1 23", "1  234", "1, 2", "1\t234", "1234 567"}) {
        expectThrows<std::invalid_argument>([&]() { parseMoney(value); }, value);
    }
    expectThrows<std::invalid_argument>([]() {
        Expense(1, Date(2026, 1, 1), " \xC2\xA0\xE2\x80\xAF ", 1, "");
    }, "Категория только из пробелов");
}

void testManualReload(const TestDirectory& dir) {
    const std::string path = dir.file("reload.csv");
    FileRepository repo(path);
    ExpenseTracker tracker;
    tracker.add(Expense(1, Date(2026, 1, 1), "A", 12345, ""));
    repo.save(tracker.expenses());
    check(std::remove(path.c_str()) == 0, "Удаление учебного CSV");
    // Повторный запрос, пропавший файл, восстановление из памяти, удаление,
    // затем загрузка корректного CSV без записей.
    std::istringstream input("8\n?\nДа\n5\n7\n4\n1\nдА\n8\n0\n");
    std::ostringstream output;
    std::streambuf* in = std::cin.rdbuf(input.rdbuf());
    std::streambuf* out = std::cout.rdbuf(output.rdbuf());
    const int status = ConsoleUI(tracker, repo).run();
    std::cin.rdbuf(in);
    std::cout.rdbuf(out);
    check(status == 0, "Возврат из меню");
    for (const char* part : {"Ответьте", "в памяти", "Итого: 123,45", "Данные сохранены",
                             "Расход удалён", "Загружено записей: 0"}) {
        check(output.str().find(part) != std::string::npos, part);
    }
    check(repo.load().empty(), "Пустой журнал с заголовком");
    (void)std::remove(path.c_str());
}

int main() {
    try {
        testDate();
        testMoney();
        testExpenseValidation();
        testTrackerCrud();
        testTotalAndOverflow();
        testCategoryShares();
        testPeriodFilter();
        TestDirectory dir;
        testMoveAndCopy();
        testInputRules();
        testManualReload(dir);
        testFileRoundTrip(dir);
        testCorruptFile(dir);
        testMemoryRepository();
        testBulkLoad();
#ifdef _WIN32
        testFailedFileReplacement(dir);
#endif
        std::cout << "Все проверки пройдены.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << "\n";
        return 1;
    }
}
