#include "cli/Menus.h"

#include <iostream>
#include "Format.h"
#include "cli/Console.h"

using MasterData::Kind;

namespace {
    const int PAGE_SIZE = 15;

    // One transaction with names looked up, used by the forms below.
    struct TransactionView {
        bool isIncome = true;
        std::string id;
        Date date;
        std::string refId;          // source id (income) or category id (expense)
        long long amount = 0;
        std::string walletId;
        std::string description;
        std::string recurringId;
    };

    TransactionView viewOf(const FinanceData& data, const Transactions::TransactionRef& ref) {
        TransactionView v;
        v.isIncome = ref.isIncome;
        if (ref.isIncome) {
            const Income& t = data.incomes[ref.index];
            v.id = t.getId(); v.date = t.getDate(); v.refId = t.getSourceId(); v.amount = t.getAmount();
            v.walletId = t.getWalletId(); v.description = t.getDescription(); v.recurringId = t.getRecurringId();
        } else {
            const Expense& t = data.expenses[ref.index];
            v.id = t.getId(); v.date = t.getDate(); v.refId = t.getCategoryId(); v.amount = t.getAmount();
            v.walletId = t.getWalletId(); v.description = t.getDescription(); v.recurringId = t.getRecurringId();
        }
        return v;
    }

    std::string refName(const FinanceData& data, const TransactionView& v) {
        return v.isIncome ? MasterData::getSourceName(data, v.refId) : MasterData::getCategoryName(data, v.refId);
    }

    void printDetails(const FinanceData& data, const TransactionView& v) {
        Console::separator();
        if (!v.id.empty()) std::cout << "   ID:          " << v.id << '\n';
        std::cout << "   Type:        " << (v.isIncome ? Console::green("Income") : Console::red("Expense")) << '\n'
                  << "   Date:        " << v.date.toString() << '\n'
                  << "   " << (v.isIncome ? "Source:      " : "Category:    ") << refName(data, v) << '\n'
                  << "   Amount:      " << Console::vnd(v.amount) << '\n'
                  << "   Wallet:      " << MasterData::getWalletName(data, v.walletId) << '\n'
                  << "   Description: " << (v.description.empty() ? Console::gray("(none)") : v.description) << '\n';
        if (!v.recurringId.empty()) std::cout << "   Created by:  recurring item " << v.recurringId << '\n';
        Console::separator();
    }

    std::string lower(std::string text) {
        for (size_t i = 0; i < text.size(); i++) {
            if (text[i] >= 'A' && text[i] <= 'Z') text[i] = (char)(text[i] - 'A' + 'a');
        }
        return text;
    }

    struct Filter {
        std::string search;
        int type = 0;               // 0 = all, 1 = income, 2 = expense
        std::string walletId;       // "" = all wallets

        bool active() const { return !search.empty() || type != 0 || !walletId.empty(); }
    };

    bool matches(const FinanceData& data, const Transactions::TransactionRef& ref, const Filter& filter) {
        if (filter.type == 1 && !ref.isIncome) return false;
        if (filter.type == 2 && ref.isIncome) return false;
        TransactionView v = viewOf(data, ref);
        if (!filter.walletId.empty() && v.walletId != filter.walletId) return false;
        if (filter.search.empty()) return true;
        std::string text = lower(v.description + " " + refName(data, v) + " "
                                 + MasterData::getWalletName(data, v.walletId) + " " + v.date.toString() + " " + v.id);
        return text.find(lower(filter.search)) != std::string::npos;
    }

    void editFilter(const FinanceData& data, Filter& filter) {
        Console::section("SEARCH / FILTER");
        filter.search = Console::readText("Search text (description, name, wallet, date; '-' = none)",
                                          filter.search, true);
        std::cout << "   1. All types   2. Income only   3. Expense only\n";
        filter.type = Console::readChoice("Type: ", 1, 3) - 1;
        if (!data.wallets.isEmpty() && Console::confirm("Only one wallet?")) {
            std::string id = filter.walletId;
            if (Menus::pickItem(data, Kind::WALLET, id)) filter.walletId = id;
        } else {
            filter.walletId = "";
        }
    }

    // Returns true if the transaction was changed (the Dashboard is shown next).
    bool editTransaction(Cli::AppState& app, const Transactions::TransactionRef& ref) {
        FinanceData& data = app.data;
        TransactionView v = viewOf(data, ref);
        Console::clear();
        Console::title(std::string("EDIT ") + (v.isIncome ? "INCOME " : "EXPENSE ") + v.id);
        printDetails(data, v);
        Console::info("Press Enter to keep the value in [brackets].");

        v.date = Console::readDate("Date (dd/mm/yyyy)", v.date);
        Console::section(v.isIncome ? "INCOME SOURCE" : "EXPENSE CATEGORY");
        if (!Menus::pickItem(data, v.isIncome ? Kind::SOURCE : Kind::CATEGORY, v.refId)) return false;
        v.amount = Console::readAmount("Amount (VND)", v.amount);
        Console::section("WALLET");
        if (!Menus::pickItem(data, Kind::WALLET, v.walletId)) return false;
        v.description = Console::readText("Description ('-' = clear)", v.description, true);

        printDetails(data, v);
        if (!Console::confirm("Save these changes?")) return false;
        bool ok = v.isIncome
            ? Transactions::updateIncome(data, ref.index,
                  Income(v.id, v.date, v.refId, v.amount, v.walletId, v.description, v.recurringId))
            : Transactions::updateExpense(data, ref.index,
                  Expense(v.id, v.date, v.refId, v.amount, v.walletId, v.description, v.recurringId));
        if (!ok) {
            Console::error("Could not save: the source, category or wallet no longer exists.");
            Console::pause("Press Enter to continue...");
            return false;
        }
        Cli::finishAction(app, "Changes to " + v.id + " saved.");
        return true;
    }

    bool deleteTransaction(Cli::AppState& app, const Transactions::TransactionRef& ref) {
        TransactionView v = viewOf(app.data, ref);
        Console::section("DELETE TRANSACTION");
        printDetails(app.data, v);
        if (!Console::confirm("Delete this transaction? This cannot be undone.")) return false;
        if (!Transactions::deleteTransaction(app.data, ref)) {
            Console::error("This transaction no longer exists.");
            Console::pause("Press Enter to continue...");
            return false;
        }
        Cli::finishAction(app, "Transaction " + v.id + " deleted.");
        return true;
    }
}

namespace Menus {

void addTransaction(Cli::AppState& app, bool isIncome) {
    FinanceData& data = app.data;
    Kind refKind = isIncome ? Kind::SOURCE : Kind::CATEGORY;

    Console::clear();
    Console::title(isIncome ? "ADD INCOME" : "ADD EXPENSE");
    if (MasterData::count(data, refKind) == 0 || data.wallets.isEmpty()) {
        Console::error("You need at least one " + kindName(refKind) + " and one wallet first.");
        Console::info("Add them in Master data (menu 5 on the Dashboard).");
        Console::pause();
        return;
    }
    Console::info("Press Enter to use the value in [brackets]. Choose 0 in a list to cancel.");

    TransactionView v;
    v.isIncome = isIncome;
    v.date = Console::readDate("Date (dd/mm/yyyy)", Date::today());
    Console::section(isIncome ? "INCOME SOURCE" : "EXPENSE CATEGORY");
    if (!pickItem(data, refKind, v.refId)) return;
    v.amount = Console::readAmount("Amount (VND)");
    Console::section("WALLET");
    if (!pickItem(data, Kind::WALLET, v.walletId)) return;
    v.description = Console::readText("Description (optional)");

    printDetails(data, v);
    if (!Console::confirm(isIncome ? "Save this income?" : "Save this expense?")) {
        app.notice = "Cancelled. Nothing was saved.";
        return;
    }
    std::string id = isIncome
        ? Transactions::addIncomeRecord(data, v.date, v.refId, v.amount, v.walletId, v.description)
        : Transactions::addExpenseRecord(data, v.date, v.refId, v.amount, v.walletId, v.description);
    if (id.empty()) {
        app.warning = "Could not save the transaction.";
        return;
    }
    Cli::finishAction(app, std::string(isIncome ? "Income " : "Expense ") + id + " saved.");
}

void transactions(Cli::AppState& app) {
    FinanceData& data = app.data;
    Filter filter;
    int page = 0;

    while (true) {
        DynamicArray<Transactions::TransactionRef> sorted = Transactions::getSortedTransactions(data);
        DynamicArray<Transactions::TransactionRef> shown;
        long long income = 0, expense = 0;
        for (int i = 0; i < sorted.size(); i++) {
            if (!matches(data, sorted[i], filter)) continue;
            shown.add(sorted[i]);
            if (sorted[i].isIncome) income += data.incomes[sorted[i].index].getAmount();
            else expense += data.expenses[sorted[i].index].getAmount();
        }
        int pages = shown.isEmpty() ? 1 : (shown.size() + PAGE_SIZE - 1) / PAGE_SIZE;
        if (page >= pages) page = pages - 1;

        Console::clear();
        Console::title("TRANSACTIONS", "newest first");
        if (filter.active()) {
            std::string text = "Filter:";
            if (!filter.search.empty()) text += " text \"" + filter.search + "\"";
            if (filter.type == 1) text += " income only";
            if (filter.type == 2) text += " expense only";
            if (!filter.walletId.empty()) text += " wallet " + MasterData::getWalletName(data, filter.walletId);
            Console::info(text);
        }
        std::cout << '\n';
        if (shown.isEmpty()) {
            std::cout << Console::gray(filter.active() ? "   No transactions match the filter."
                                                       : "   No transactions yet.") << '\n';
        } else {
            transactionHeader();
            for (int i = page * PAGE_SIZE; i < shown.size() && i < (page + 1) * PAGE_SIZE; i++) {
                transactionRow(data, shown[i], i + 1);
            }
            Console::separator();
            std::cout << "   Page " << page + 1 << "/" << pages << "  -  " << shown.size() << " transaction(s)"
                      << "   Income: " << Console::green(Format::money(income))
                      << "   Expense: " << Console::red(Format::money(expense)) << '\n';
        }

        Console::section("OPTIONS");
        std::cout << "   1. Next page      3. Search / filter   5. Edit a transaction\n"
                  << "   2. Previous page  4. Clear filter      6. Delete a transaction\n"
                  << "   0. Back to Dashboard\n";
        Console::separator();
        int choice = Console::readChoice("Your choice: ", 0, 6);
        if (choice == 0) return;
        if (choice == 1) { if (page + 1 < pages) page++; continue; }
        if (choice == 2) { if (page > 0) page--; continue; }
        if (choice == 3) { editFilter(data, filter); page = 0; continue; }
        if (choice == 4) { filter = Filter(); page = 0; continue; }

        if (shown.isEmpty()) {
            Console::error("There is nothing to choose.");
            Console::pause("Press Enter to continue...");
            continue;
        }
        int number = Console::readChoice("Transaction # (0 = cancel): ", 0, shown.size());
        if (number == 0) continue;
        bool done = choice == 5 ? editTransaction(app, shown[number - 1])
                                : deleteTransaction(app, shown[number - 1]);
        if (done) return;
    }
}

}
