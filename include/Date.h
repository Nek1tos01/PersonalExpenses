#pragma once
#include <string>

// Календарная дата без времени. Проверяет корректность при создании
// и позволяет сравнивать даты, что нужно для отчётов за период.
class Date {
public:
    Date(int year, int month, int day);

    // Поддерживает "2026-11-17" и "17.11.2026".
    static Date parse(const std::string& text);

    // Не бросает исключение: при ошибке возвращает false и не меняет out.
    static bool tryParse(const std::string& text, Date& out);

    int year() const { return year_; }
    int month() const { return month_; }
    int day() const { return day_; }

    std::string toString() const;

    bool operator<(const Date& other) const;
    bool operator<=(const Date& other) const;
    bool operator==(const Date& other) const;
    bool operator!=(const Date& other) const;

private:
    int year_;
    int month_;
    int day_;

    static bool isLeapYear(int year);
    static int daysInMonth(int year, int month);
};
