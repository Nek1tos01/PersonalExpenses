#include "Date.h"
#include "Text.h"
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
bool isDigits(const std::string& text) {
    if (text.empty()) {
        return false;
    }
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
    }
    return true;
}

int toInt(const std::string& text) {
    int value = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        value = value * 10 + (text[i] - '0');
    }
    return value;
}
}

Date::Date(int year, int month, int day)
    : year_(year), month_(month), day_(day) {
    if (year_ < 1900 || year_ > 2100) {
        throw std::invalid_argument("Год должен быть в диапазоне 1900..2100");
    }
    if (month_ < 1 || month_ > 12) {
        throw std::invalid_argument("Месяц должен быть в диапазоне 1..12");
    }
    if (day_ < 1 || day_ > daysInMonth(year_, month_)) {
        throw std::invalid_argument("Некорректный день месяца");
    }
}

Date Date::parse(const std::string& text) {
    const std::string value = trim(text);

    if (value.size() == 10 && value[4] == '-' && value[7] == '-') {
        const std::string year = value.substr(0, 4);
        const std::string month = value.substr(5, 2);
        const std::string day = value.substr(8, 2);
        if (!isDigits(year) || !isDigits(month) || !isDigits(day)) {
            throw std::invalid_argument("Дата должна быть в формате ГГГГ-ММ-ДД");
        }
        return Date(toInt(year), toInt(month), toInt(day));
    }

    if (value.size() == 10 && value[2] == '.' && value[5] == '.') {
        const std::string day = value.substr(0, 2);
        const std::string month = value.substr(3, 2);
        const std::string year = value.substr(6, 4);
        if (!isDigits(year) || !isDigits(month) || !isDigits(day)) {
            throw std::invalid_argument("Дата должна быть в формате ДД.ММ.ГГГГ");
        }
        return Date(toInt(year), toInt(month), toInt(day));
    }

    throw std::invalid_argument(
        "Дата должна быть в формате ГГГГ-ММ-ДД или ДД.ММ.ГГГГ");
}

bool Date::tryParse(const std::string& text, Date& out) {
    try {
        out = parse(text);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

std::string Date::toString() const {
    std::ostringstream output;
    output << std::setfill('0')
           << std::setw(4) << year_ << '-'
           << std::setw(2) << month_ << '-'
           << std::setw(2) << day_;
    return output.str();
}

bool Date::operator<(const Date& other) const {
    if (year_ != other.year_) {
        return year_ < other.year_;
    }
    if (month_ != other.month_) {
        return month_ < other.month_;
    }
    return day_ < other.day_;
}

bool Date::operator<=(const Date& other) const {
    return !(other < *this);
}

bool Date::operator==(const Date& other) const {
    return year_ == other.year_ && month_ == other.month_ && day_ == other.day_;
}

bool Date::operator!=(const Date& other) const {
    return !(*this == other);
}

bool Date::isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int Date::daysInMonth(int year, int month) {
    static const int days[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month - 1];
}
