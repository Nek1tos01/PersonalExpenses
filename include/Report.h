#pragma once
#include "Date.h"
#include "ExpenseTracker.h"
#include <memory>
#include <string>
#include <vector>

// Абстрактный отчёт: конкретные виды отчётов подставляются через базовый интерфейс.
class Report {
public:
    virtual ~Report() {}
    virtual std::string title() const = 0;
    virtual std::vector<std::string> lines() const = 0;
};

class CategoryReport : public Report {
public:
    explicit CategoryReport(const ExpenseTracker& tracker);

    std::string title() const override;
    std::vector<std::string> lines() const override;

private:
    const ExpenseTracker& tracker_;
};

class PeriodReport : public Report {
public:
    PeriodReport(const ExpenseTracker& tracker, const Date& from, const Date& to);

    std::string title() const override;
    std::vector<std::string> lines() const override;

private:
    const ExpenseTracker& tracker_;
    Date from_;
    Date to_;
};

class ForecastReport : public Report {
public:
    ForecastReport(const ExpenseTracker& tracker, const Date& target);
    std::string title() const override;
    std::vector<std::string> lines() const override;

private:
    const ExpenseTracker& tracker_;
    Date target_;
};

// Фабрика скрывает от меню конкретные классы отчётов.
class ReportFactory {
public:
    static std::unique_ptr<Report> forecast(const ExpenseTracker& tracker,
                                            const Date& target);
    static std::unique_ptr<Report> category(const ExpenseTracker& tracker);
    static std::unique_ptr<Report> period(const ExpenseTracker& tracker,
                                          const Date& from, const Date& to);
};
