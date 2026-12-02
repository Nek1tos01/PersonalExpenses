#include "Report.h"
#include "Money.h"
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

std::unique_ptr<Report> ReportFactory::category(
    const ExpenseTracker& tracker) {
    return std::unique_ptr<Report>(new CategoryReport(tracker));
}

std::unique_ptr<Report> ReportFactory::period(
    const ExpenseTracker& tracker, const Date& from, const Date& to) {
    return std::unique_ptr<Report>(new PeriodReport(tracker, from, to));
}
