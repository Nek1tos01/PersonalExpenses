#include "Report.h"
#include "Money.h"
#include <algorithm>
#include <array>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
std::string formatShare(double value) {
    std::ostringstream output;
    output << std::fixed << std::setprecision(1) << value;
    std::string result = output.str();
    for (std::size_t i = 0; i < result.size(); ++i) {
        if (result[i] == '.') {
            result[i] = ',';
        }
    }
    return result;
}
}

CategoryReport::CategoryReport(const ExpenseTracker& tracker)
    : tracker_(tracker) {
}

std::string CategoryReport::title() const {
    return "Отчёт по категориям";
}

std::vector<std::string> CategoryReport::lines() const {
    std::vector<std::string> result;
    const std::vector<CategoryTotal> totals = tracker_.byCategory();
    if (totals.empty()) {
        result.push_back("Расходов пока нет.");
        return result;
    }

    for (std::size_t i = 0; i < totals.size(); ++i) {
        std::ostringstream line;
        line << totals[i].category << ": " << formatRubles(totals[i].amount)
             << " (" << formatShare(totals[i].share) << "%)";
        result.push_back(line.str());
    }
    result.push_back("Итого: " + formatRubles(tracker_.total()));
    return result;
}

PeriodReport::PeriodReport(const ExpenseTracker& tracker,
                           const Date& from, const Date& to)
    : tracker_(tracker), from_(from), to_(to) {
    if (to_ < from_) {
        throw std::invalid_argument("Начало периода позже его конца");
    }
}

std::string PeriodReport::title() const {
    return "Отчёт за период: " + from_.toString() + " — " + to_.toString();
}

std::vector<std::string> PeriodReport::lines() const {
    std::vector<std::string> result;
    const std::vector<Expense> subset = tracker_.byPeriod(from_, to_);
    if (subset.empty()) {
        result.push_back("За выбранный период расходов нет.");
        return result;
    }

    const std::vector<CategoryTotal> totals = tracker_.byCategory(subset);
    for (std::size_t i = 0; i < totals.size(); ++i) {
        std::ostringstream line;
        line << totals[i].category << ": " << formatRubles(totals[i].amount)
             << " (" << formatShare(totals[i].share) << "%)";
        result.push_back(line.str());
    }
    result.push_back("Итого за период: " +
                     formatRubles(ExpenseTracker::sum(subset)));
    return result;
}

namespace {
int monthIndex(const Date& date) {
    return date.year() * 12 + date.month() - 1;
}

// Деление до умножения сохраняет точность и исключает переполнение.
Money weightedMean(Money a, Money b, Money c) {
    const Money whole = a / 6 + 2 * (b / 6) + 3 * (c / 6);
    const Money rest = a % 6 + 2 * (b % 6) + 3 * (c % 6);
    return whole + (rest + 3) / 6;
}

typedef std::array<Money, 3> Estimates;

Estimates predict(Money a, Money b, Money c) {
    const Money total = a + b + c;
    return {{c, total / 3 + (total % 3 == 2), weightedMean(a, b, c)}};
}
}

ForecastReport::ForecastReport(const ExpenseTracker& tracker, const Date& target)
    : tracker_(tracker), target_(target) {
}

std::string ForecastReport::title() const {
    return "Прогноз расходов на " + target_.toString().substr(0, 7);
}

std::vector<std::string> ForecastReport::lines() const {
    // Только предшествующие месяцы. Пропуск обрывает ряд наблюдений.
    std::array<Money, 12> months = {};
    for (const Expense& expense : tracker_.expenses()) {
        const int lag = monthIndex(target_) - monthIndex(expense.date());
        if (lag >= 1 && lag <= 12) {
            months[12 - lag] += expense.amount();
        }
    }
    std::size_t begin = months.size();
    while (begin > 0 && months[begin - 1] > 0) {
        --begin;
    }
    if (months.size() - begin < 6) {
        return {"Нужно хотя бы 6 месяцев подряд с расходами перед выбранным месяцем."};
    }

    // В каждой точке доступны только три предыдущих итога.
    std::array<long double, 3> errors = {};
    for (std::size_t i = begin + 3; i < months.size(); ++i) {
        const Estimates estimates = predict(months[i-3], months[i-2], months[i-1]);
        for (std::size_t j = 0; j < errors.size(); ++j) {
            const Money delta = estimates[j] - months[i];
            errors[j] += delta < 0 ? -delta : delta;
        }
    }
    const std::size_t best = std::min_element(errors.begin(), errors.end()) - errors.begin();
    const Estimates next = predict(months[9], months[10], months[11]);
    const char* names[] = {"Последний месяц", "Среднее за 3 месяца",
                           "Взвешенное среднее (1:2:3)"};
    const std::size_t count = months.size() - begin - 3;
    std::ostringstream details;
    details << "Месяцев в истории: " << months.size() - begin
            << ". Проверок: " << count << ".";
    std::vector<std::string> result = {
        details.str(), "Средняя абсолютная ошибка на прошлых месяцах:"};
    for (std::size_t j = 0; j < errors.size(); ++j) {
        const Money mae = static_cast<Money>(errors[j] / count + 0.5L);
        result.push_back(std::string(names[j]) + ": " + formatRubles(mae));
    }
    result.push_back(std::string("Выбран метод: ") + names[best]);
    result.push_back("Оценка на месяц: " + formatRubles(next[best]));
    result.push_back("Проверьте полноту записей за предыдущие месяцы.");
    return result;
}

std::unique_ptr<Report> ReportFactory::forecast(
    const ExpenseTracker& tracker, const Date& target) {
    return std::unique_ptr<Report>(new ForecastReport(tracker, target));
}

std::unique_ptr<Report> ReportFactory::category(
    const ExpenseTracker& tracker) {
    return std::unique_ptr<Report>(new CategoryReport(tracker));
}

std::unique_ptr<Report> ReportFactory::period(
    const ExpenseTracker& tracker, const Date& from, const Date& to) {
    return std::unique_ptr<Report>(new PeriodReport(tracker, from, to));
}
