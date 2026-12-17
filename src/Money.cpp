#include "Money.h"
#include "Text.h"
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace {
long long parseDigits(const std::string& digits, const std::string& field) {
    if (digits.empty()) {
        throw std::invalid_argument(field + " не указана");
    }
    long long value = 0;
    for (std::size_t i = 0; i < digits.size(); ++i) {
        const char c = digits[i];
        if (c < '0' || c > '9') {
            throw std::invalid_argument(field + " должна содержать только цифры");
        }
        const int digit = c - '0';
        if (value > (std::numeric_limits<long long>::max() - digit) / 10) {
            throw std::overflow_error(field + " слишком велика");
        }
        value = value * 10 + digit;
    }
    return value;
}
}

Money parseMoney(const std::string& text) {
    const std::string cleaned = normalizeSpaces(trim(text));
    if (cleaned.empty()) {
        throw std::invalid_argument("Сумма не указана");
    }

    bool negative = false;
    std::size_t position = 0;
    if (cleaned[0] == '+' || cleaned[0] == '-') {
        negative = cleaned[0] == '-';
        position = 1;
    }
    if (position >= cleaned.size()) {
        throw std::invalid_argument("Сумма не указана");
    }

    const std::size_t separator = cleaned.find_first_of(",.", position);
    if (separator != std::string::npos &&
        cleaned.find_first_of(",.", separator + 1) != std::string::npos) {
        throw std::invalid_argument("Сумма содержит несколько разделителей");
    }

    std::string rublesPart = separator == std::string::npos
        ? cleaned.substr(position)
        : cleaned.substr(position, separator - position);
    const std::string kopecksPart = separator == std::string::npos
        ? std::string()
        : cleaned.substr(separator + 1);

    if (rublesPart.find(' ') != std::string::npos) {
        std::string digits;
        std::size_t group = 0;
        bool first = true;
        for (std::size_t i = 0; i <= rublesPart.size(); ++i) {
            if (i == rublesPart.size() || rublesPart[i] == ' ') {
                if (group == 0 || group > 3 || (!first && group != 3)) {
                    throw std::invalid_argument("Разделяйте тысячи группами по три цифры");
                }
                first = false;
                group = 0;
            } else {
                digits += rublesPart[i];
                ++group;
            }
        }
        rublesPart.swap(digits);
    }

    if (rublesPart.empty() && kopecksPart.empty()) {
        throw std::invalid_argument("Сумма не указана");
    }
    if (kopecksPart.size() > 2) {
        throw std::invalid_argument("После разделителя допускается не более двух цифр");
    }

    const long long rubles = rublesPart.empty()
        ? 0
        : parseDigits(rublesPart, "Сумма");

    long long kopecks = 0;
    if (!kopecksPart.empty()) {
        kopecks = parseDigits(kopecksPart, "Копейки");
        if (kopecksPart.size() == 1) {
            kopecks *= 10;
        }
    }

    if (rubles > (std::numeric_limits<long long>::max() - kopecks) / 100) {
        throw std::overflow_error("Сумма слишком велика");
    }

    const long long value = rubles * 100 + kopecks;
    return negative ? -value : value;
}

std::string formatMoney(Money amount) {
    const bool negative = amount < 0;
    const unsigned long long value = negative
        ? 0ULL - static_cast<unsigned long long>(amount)
        : static_cast<unsigned long long>(amount);

    const unsigned long long rubles = value / 100;
    const unsigned int kopecks = static_cast<unsigned int>(value % 100);

    std::ostringstream digitsStream;
    digitsStream << rubles;
    const std::string digits = digitsStream.str();

    std::string grouped;
    for (std::size_t i = digits.size(); i > 0; --i) {
        grouped.insert(grouped.begin(), digits[i - 1]);
        const std::size_t placed = digits.size() - i + 1;
        if (placed % 3 == 0 && i > 1) {
            grouped.insert(grouped.begin(), ' ');
        }
    }

    std::ostringstream output;
    if (negative) {
        output << '-';
    }
    output << grouped << ',' << std::setw(2) << std::setfill('0') << kopecks;
    return output.str();
}

std::string formatRubles(Money amount) {
    return formatMoney(amount) + " руб.";
}
