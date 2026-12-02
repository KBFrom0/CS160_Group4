#include "cli/Menus.h"

#include <iostream>
#include <cstdlib>
#include "AnnualStatistics.h"
#include "Format.h"
#include "Statistics.h"
#include "cli/Console.h"

using MasterData::Kind;

namespace {
    const int BAR_WIDTH = 20;

    std::string bar(long long value, long long max) {
        int length = max > 0 ? (int)(value * BAR_WIDTH / max) : 0;
        if (value > 0 && length == 0) length = 1;
        return std::string(length, '#');
    }

    std::string percent(long long value, long long total) {
        if (total <= 0) return "0%";
        long long tenths = value * 1000 / total;
        return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10) + "%";
    }

    void summaryLines(const Statistics::PeriodSummary& s) {
        std::cout << "   Total income:   " << Console::padLeft(Console::green(Format::money(s.totalIncome)), 18) << " VND\n"
                  << "   Total expense:  " << Console::padLeft(Console::red(Format::money(s.totalExpense)), 18) << " VND\n"
                  << "   Net balance:    " << Console::padLeft(Console::signedVnd(s.net()), 18) << " VND\n";
    }

    // Asks for a date range. Default: from the 1st of this month to today.
    void readRange(Date& from, Date& to) {
        Date today = Date::today();
        from = Console::readDate("From date (dd/mm/yyyy)", Date(1, today.getMonth(), today.getYear()));
        while (true) {
            to = Console::readDate("To date   (dd/mm/yyyy)", today < from ? from : today);
            if (to >= from) return;
            Console::error("The end date must be on or after " + from.toString() + ".");
        }
    }

    // Reads "2025", "2024, 2025" or "2023-2025". Default: this year.
    DynamicArray<int> readYears() {
        int thisYear = Date::today().getYear();
        while (true) {
            std::string text = Console::readLine("Year(s), e.g. 2025 or 2024,2025 or 2023-2025 "
                                                 + Console::gray("[" + std::to_string(thisYear) + "]") + ": ");
            DynamicArray<int> years;
            if (text.empty()) {
                years.add(thisYear);
                return years;
            }
            bool valid = true;
            size_t start = 0;
            while (valid && start <= text.size()) {
                size_t comma = text.find(',', start);
                std::string part = text.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
                start = comma == std::string::npos ? text.size() + 1 : comma + 1;

                std::string clean;
                for (size_t i = 0; i < part.size(); i++) if (part[i] != ' ') clean += part[i];
                size_t dash = clean.find('-');
                std::string a = dash == std::string::npos ? clean : clean.substr(0, dash);
                std::string b = dash == std::string::npos ? clean : clean.substr(dash + 1);
                bool digits = a.size() == 4 && b.size() == 4;
                for (size_t i = 0; i < 4 && digits; i++) {
                    if (a[i] < '0' || a[i] > '9' || b[i] < '0' || b[i] > '9') digits = false;
                }
                int first = digits ? std::atoi(a.c_str()) : 0;
                int last = digits ? std::atoi(b.c_str()) : 0;
                if (!digits || first < 1900 || last > 9999 || last < first || last - first > 100) {
                    valid = false;
                    break;
                }
                for (int y = first; y <= last; y++) {
                    if (!AnnualStatistics::containsYear(years, y)) years.add(y);
                }
            }
            if (valid && !years.isEmpty()) {
                // Sort ascending (insertion sort) so the table reads in order.
                for (int i = 1; i < years.size(); i++) {
                    int value = years[i];
                    int j = i - 1;
                    while (j >= 0 && years[j] > value) {
                        years[j + 1] = years[j];
                        j--;
                    }
                    years[j + 1] = value;
                }
                return years;
            }
            Console::error("Please enter years like 2025, 2024,2025 or 2023-2025.");
        }
    }

    std::string yearsText(const DynamicArray<int>& years) {
        std::string text;
        for (int i = 0; i < years.size(); i++) text += (i > 0 ? ", " : "") + std::to_string(years[i]);
        return text;
    }

    void byDateRange(const FinanceData& data) {
        Console::section("INCOME & EXPENSE BY DATE RANGE");
        Date from, to;
        readRange(from, to);
        Console::section("RESULT: " + from.toString() + " - " + to.toString());
        Console::separator();
        summaryLines(Statistics::summarize(data, from, to));
        Console::separator();
    }

    void byWallet(const FinanceData& data) {
        Console::section("INCOME & EXPENSE BY DATE RANGE AND WALLET");
        if (data.wallets.isEmpty()) {
            Console::error("There are no wallets yet.");
            return;
        }
        Date from, to;
        readRange(from, to);

        Console::section("RESULT: " + from.toString() + " - " + to.toString());
        std::cout << Console::gray("   " + Console::padRight("Wallet", 24) + Console::padLeft("Income", 16)
                                   + Console::padLeft("Expense", 16) + Console::padLeft("Net", 16)) << '\n';
        Console::separator();
        for (int i = 0; i < data.wallets.size(); i++) {
            Statistics::PeriodSummary s = Statistics::summarize(data, from, to, data.wallets[i].getId());
            std::cout << "   " << Console::padRight(data.wallets[i].getName(), 24)
                      << Console::padLeft(Console::green(Format::money(s.totalIncome)), 16)
                      << Console::padLeft(Console::red(Format::money(s.totalExpense)), 16)
                      << Console::padLeft(Console::signedVnd(s.net()), 16) << '\n';
        }
        Statistics::PeriodSummary all = Statistics::summarize(data, from, to);
        Console::separator();
        std::cout << "   " << Console::bold(Console::padRight("All wallets", 24))
                  << Console::padLeft(Console::green(Format::money(all.totalIncome)), 16)
                  << Console::padLeft(Console::red(Format::money(all.totalExpense)), 16)
                  << Console::padLeft(Console::signedVnd(all.net()), 16) << '\n';
    }

    void annualOverview(const FinanceData& data) {
        Console::section("ANNUAL INCOME / EXPENSE OVERVIEW");
        DynamicArray<int> years = readYears();

        Console::section("RESULT: " + yearsText(years));
        std::cout << Console::gray("   " + Console::padRight("Year", 24) + Console::padLeft("Income", 16)
                                   + Console::padLeft("Expense", 16) + Console::padLeft("Net", 16)) << '\n';
        Console::separator();
        for (int i = 0; i < years.size(); i++) {
            DynamicArray<int> one;
            one.add(years[i]);
            Statistics::PeriodSummary s = AnnualStatistics::summarizeYears(data, one);
            std::cout << "   " << Console::padRight(std::to_string(years[i]), 24)
                      << Console::padLeft(Console::green(Format::money(s.totalIncome)), 16)
                      << Console::padLeft(Console::red(Format::money(s.totalExpense)), 16)
                      << Console::padLeft(Console::signedVnd(s.net()), 16) << '\n';
        }
        Statistics::PeriodSummary all = AnnualStatistics::summarizeYears(data, years);
        Console::separator();
        std::cout << "   " << Console::bold(Console::padRight("Total", 24))
                  << Console::padLeft(Console::green(Format::money(all.totalIncome)), 16)
                  << Console::padLeft(Console::red(Format::money(all.totalExpense)), 16)
                  << Console::padLeft(Console::signedVnd(all.net()), 16) << '\n';
    }

    void annualBreakdown(const FinanceData& data, Kind kind) {
        bool income = kind == Kind::SOURCE;
        Console::section(income ? "ANNUAL INCOME BY SOURCE" : "ANNUAL EXPENSE BY CATEGORY");
        int n = MasterData::count(data, kind);
        if (n == 0) {
            Console::error("There are no " + Menus::kindName(kind, true) + " yet.");
            return;
        }
        DynamicArray<int> years = readYears();
        DynamicArray<long long> amounts = income ? AnnualStatistics::incomeBySource(data, years)
                                                 : AnnualStatistics::expenseByCategory(data, years);
        long long total = 0, max = 0;
        for (int i = 0; i < amounts.size(); i++) {
            total += amounts[i];
            if (amounts[i] > max) max = amounts[i];
        }

        Console::section("RESULT: " + yearsText(years));
        std::cout << Console::gray("   " + Console::padRight(income ? "Source" : "Category", 24)
                                   + Console::padLeft("Amount", 16) + Console::padLeft("Share", 8) + "   ") << '\n';
        Console::separator();
        for (int i = 0; i < n && i < amounts.size(); i++) {
            std::string amount = Format::money(amounts[i]);
            std::cout << "   " << Console::padRight(MasterData::nameAt(data, kind, i), 24)
                      << Console::padLeft(amounts[i] > 0 ? (income ? Console::green(amount) : Console::red(amount)) : amount, 16)
                      << Console::padLeft(percent(amounts[i], total), 8) << "   "
                      << Console::blue(bar(amounts[i], max)) << '\n';
        }
        Console::separator();
        std::cout << "   " << Console::bold(Console::padRight(income ? "Total income" : "Total expense", 24))
                  << Console::padLeft(Console::bold(Format::money(total)), 16) << " VND\n";
    }
}

namespace Menus {

void statistics(Cli::AppState& app) {
    const FinanceData& data = app.data;
    Console::clear();
    Console::title("STATISTICS & REPORTS");
    std::cout << '\n'
              << "   1. Income & expense by date range\n"
              << "   2. Income & expense by date range and wallet\n"
              << "   3. Annual overview (one or more years)\n"
              << "   4. Annual income by source\n"
              << "   5. Annual expense by category\n"
              << "   0. Back to Dashboard\n";
    Console::separator();
    switch (Console::readChoice("Your choice: ", 0, 5)) {
        case 1: byDateRange(data); break;
        case 2: byWallet(data); break;
        case 3: annualOverview(data); break;
        case 4: annualBreakdown(data, Kind::SOURCE); break;
        case 5: annualBreakdown(data, Kind::CATEGORY); break;
        default: return;
    }
    std::cout << '\n';
    Console::pause();
}

}
