#include "cli/Menus.h"

#include <iostream>
#include "Balance.h"
#include "Format.h"
#include "Statistics.h"
#include "cli/Console.h"

using MasterData::Kind;

namespace {
    const int RECENT_COUNT = 5;

    void showMessages(Cli::AppState& app) {
        if (!app.notice.empty()) Console::success(app.notice);
        if (!app.warning.empty()) Console::error(app.warning);
        app.notice = "";
        app.warning = "";
    }
}

namespace Menus {

std::string kindName(Kind kind, bool plural) {
    switch (kind) {
        case Kind::CATEGORY: return plural ? "expense categories" : "expense category";
        case Kind::SOURCE:   return plural ? "income sources" : "income source";
        default:             return plural ? "wallets" : "wallet";
    }
}

bool pickItem(const FinanceData& data, Kind kind, std::string& id) {
    int n = MasterData::count(data, kind);
    if (n == 0) {
        Console::error("There are no " + kindName(kind, true) + " yet. Add one in Master data first.");
        return false;
    }
    for (int i = 0; i < n; i++) {
        std::cout << "   " << Console::padLeft(std::to_string(i + 1), 2) << ". "
                  << MasterData::nameAt(data, kind, i) << ' '
                  << Console::gray("(" + MasterData::idAt(data, kind, i) + ")") << '\n';
    }
    std::cout << "    0. Cancel\n";

    bool hasCurrent = !id.empty();
    std::string current;
    if (hasCurrent) {
        current = kind == Kind::CATEGORY ? MasterData::getCategoryName(data, id)
                : kind == Kind::SOURCE   ? MasterData::getSourceName(data, id)
                                         : MasterData::getWalletName(data, id);
    }
    std::string name = kindName(kind);
    std::string article = (name[0] == 'a' || name[0] == 'e' || name[0] == 'i') ? "an " : "a ";
    std::string prompt = "Choose " + article + name
                       + (hasCurrent ? " " + Console::gray("[Enter = keep " + current + "]") : "") + ": ";
    while (true) {
        std::string text = Console::readLine(prompt);
        if (text.empty() && hasCurrent) return true;
        bool digits = !text.empty() && text.size() <= 6;
        for (size_t i = 0; i < text.size() && digits; i++) {
            if (text[i] < '0' || text[i] > '9') digits = false;
        }
        int choice = digits ? std::stoi(text) : -1;
        if (choice == 0) return false;
        if (choice >= 1 && choice <= n) {
            id = MasterData::idAt(data, kind, choice - 1);
            return true;
        }
        Console::error("Please enter a number from 0 to " + std::to_string(n) + ".");
    }
}

void transactionHeader() {
    std::cout << Console::gray(Console::padLeft("#", 4) + " " + Console::padRight("Date", 10) + " "
                               + Console::padRight("Source / Category", 20) + " "
                               + Console::padRight("Wallet", 14) + " " + Console::padLeft("Amount", 14) + "  "
                               + "Description") << '\n';
    Console::separator();
}

void transactionRow(const FinanceData& data, const Transactions::TransactionRef& ref, int number) {
    Date date;
    std::string name, walletId, description;
    long long amount = 0;
    bool recurring = false;
    if (ref.isIncome) {
        const Income& t = data.incomes[ref.index];
        date = t.getDate();
        name = MasterData::getSourceName(data, t.getSourceId());
        walletId = t.getWalletId();
        amount = t.getAmount();
        description = t.getDescription();
        recurring = !t.getRecurringId().empty();
    } else {
        const Expense& t = data.expenses[ref.index];
        date = t.getDate();
        name = MasterData::getCategoryName(data, t.getCategoryId());
        walletId = t.getWalletId();
        amount = -t.getAmount();
        description = t.getDescription();
        recurring = !t.getRecurringId().empty();
    }
    if (recurring) description = "(recurring) " + description;

    int descriptionWidth = Console::WIDTH - (4 + 1 + 10 + 1 + 20 + 1 + 14 + 1 + 14 + 2);
    std::cout << Console::padLeft(std::to_string(number), 4) << ' ' << date.toString() << ' '
              << Console::padRight(name, 20) << ' '
              << Console::padRight(MasterData::getWalletName(data, walletId), 14) << ' '
              << Console::padLeft(Console::signedVnd(amount), 14) << "  "
              << Console::gray(Console::padRight(description, descriptionWidth)) << '\n';
}

int dashboard(Cli::AppState& app) {
    const FinanceData& data = app.data;
    Date today = Date::today();

    Console::clear();
    Console::title("PERSONAL FINANCE MANAGER - DASHBOARD", today.toString());
    std::cout << " Hello, " << Console::bold(app.nickname) << "!\n";
    showMessages(app);

    // Total balance and wallets
    long long total = Balance::totalBalance(data);
    Console::section("TOTAL BALANCE");
    std::cout << "   " << Console::bold(total < 0 ? Console::red(Console::vnd(total)) : Console::vnd(total)) << '\n';

    Console::section("WALLET BALANCES");
    if (data.wallets.isEmpty()) {
        std::cout << Console::gray("   No wallets yet. Add one in Master data (5).") << '\n';
    }
    for (int i = 0; i < data.wallets.size(); i++) {
        long long balance = Balance::walletBalance(data, data.wallets[i].getId());
        std::string text = Format::money(balance);
        std::cout << "   " << Console::padRight(data.wallets[i].getName(), 30)
                  << Console::padLeft(balance < 0 ? Console::red(text) : text, 18) << '\n';
    }

    // This month
    Date first(1, today.getMonth(), today.getYear());
    Date last(Date::daysInMonth(today.getMonth(), today.getYear()), today.getMonth(), today.getYear());
    Statistics::PeriodSummary month = Statistics::summarize(data, first, last);
    Console::section("THIS MONTH (" + Format::monthName(today.getMonth()) + " " + std::to_string(today.getYear()) + ")");
    std::cout << "   Income: " << Console::green(Format::money(month.totalIncome))
              << "    Expense: " << Console::red(Format::money(month.totalExpense))
              << "    Net: " << Console::signedVnd(month.net()) << '\n';

    // Recent transactions
    Console::section("RECENT TRANSACTIONS");
    DynamicArray<Transactions::TransactionRef> sorted = Transactions::getSortedTransactions(data);
    if (sorted.isEmpty()) {
        std::cout << Console::gray("   No transactions yet. Add your first income or expense (1, 2).") << '\n';
    } else {
        transactionHeader();
        for (int i = 0; i < sorted.size() && i < RECENT_COUNT; i++) transactionRow(data, sorted[i], i + 1);
    }

    // Menu (numbers must match DashboardChoice in Cli.cpp)
    Console::section("MENU");
    std::cout << "   1. Add income                  5. Master data (categories, sources, wallets)\n"
              << "   2. Add expense                 6. Statistics & reports\n"
              << "   3. Transactions (view, edit)   7. Settings\n"
              << "   4. Recurring transactions      8. Log out\n"
              << "   0. Exit\n";
    Console::separator();
    return Console::readChoice("Your choice: ", 0, 8);
}

}
