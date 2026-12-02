#include "cli/Menus.h"

#include <iostream>
#include "Format.h"
#include "Recurring.h"
#include "cli/Console.h"

using MasterData::Kind;

namespace {
    std::string refName(const FinanceData& data, const RecurringTransaction& r) {
        return r.getType() == TransactionType::INCOME ? MasterData::getSourceName(data, r.getRefId())
                                                      : MasterData::getCategoryName(data, r.getRefId());
    }

    void printList(const FinanceData& data) {
        if (data.recurrings.isEmpty()) {
            std::cout << Console::gray("   No recurring transactions yet. Add rent, salary, subscriptions...") << '\n';
            return;
        }
        std::cout << Console::gray(Console::padLeft("#", 3) + " " + Console::padRight("ID", 7)
                                   + Console::padRight("Source / Category", 20) + " "
                                   + Console::padRight("Wallet", 14) + " " + Console::padLeft("Amount", 13) + "  "
                                   + Console::padRight("From", 11) + Console::padRight("To", 11) + "Description") << '\n';
        Console::separator();
        int descriptionWidth = Console::WIDTH - (3 + 1 + 7 + 20 + 1 + 14 + 1 + 13 + 2 + 11 + 11);
        for (int i = 0; i < data.recurrings.size(); i++) {
            const RecurringTransaction& r = data.recurrings[i];
            bool income = r.getType() == TransactionType::INCOME;
            std::cout << Console::padLeft(std::to_string(i + 1), 3) << ' ' << Console::padRight(r.getId(), 7)
                      << Console::padRight(refName(data, r), 20) << ' '
                      << Console::padRight(MasterData::getWalletName(data, r.getWalletId()), 14) << ' '
                      << Console::padLeft(Console::signedVnd(income ? r.getAmount() : -r.getAmount()), 13) << "  "
                      << Console::padRight(r.getStartDate().toString(), 11)
                      << Console::padRight(r.getHasEndDate() ? r.getEndDate().toString() : "no end", 11)
                      << Console::gray(Console::padRight(r.getDescription(), descriptionWidth)) << '\n';
        }
    }

    // Asks for every field. `item` holds the current values when editing.
    // Returns false if the user cancels.
    bool fillForm(const FinanceData& data, RecurringTransaction& item, bool editing) {
        bool income = item.getType() == TransactionType::INCOME;
        Kind refKind = income ? Kind::SOURCE : Kind::CATEGORY;
        if (MasterData::count(data, refKind) == 0 || data.wallets.isEmpty()) {
            Console::error("You need at least one " + Menus::kindName(refKind) + " and one wallet first.");
            Console::info("Add them in Master data (menu 5 on the Dashboard).");
            Console::pause("Press Enter to continue...");
            return false;
        }

        Console::section(income ? "INCOME SOURCE" : "EXPENSE CATEGORY");
        std::string refId = item.getRefId();
        if (!Menus::pickItem(data, refKind, refId)) return false;
        long long amount = Console::readAmount("Amount per month (VND)", editing ? item.getAmount() : 0);
        Console::section("WALLET");
        std::string walletId = item.getWalletId();
        if (!Menus::pickItem(data, Kind::WALLET, walletId)) return false;
        std::string description = editing ? Console::readText("Description ('-' = clear)", item.getDescription(), true)
                                          : Console::readText("Description (optional)");

        Console::section("APPLICABLE TIME");
        Date start = Console::readDate("Start date (dd/mm/yyyy)", item.getStartDate());
        Date end;
        bool hasEnd = false;
        while (true) {
            std::string hint = editing && item.getHasEndDate()
                ? " (now " + item.getEndDate().toString() + ", leave empty for no end date)"
                : " (leave empty if it never ends)";
            hasEnd = Console::readOptionalDate("End date" + hint, end);
            if (!hasEnd || end >= start) break;
            Console::error("End date must be on or after the start date.");
        }

        item = RecurringTransaction(item.getId(), item.getType(), refId, amount, walletId, description,
                                    start, hasEnd, hasEnd ? end : start);
        return true;
    }

    void printDetails(const FinanceData& data, const RecurringTransaction& r) {
        bool income = r.getType() == TransactionType::INCOME;
        Console::separator();
        std::cout << "   Type:        " << (income ? Console::green("Income") : Console::red("Expense")) << ", every month\n"
                  << "   " << (income ? "Source:      " : "Category:    ") << refName(data, r) << '\n'
                  << "   Amount:      " << Console::vnd(r.getAmount()) << '\n'
                  << "   Wallet:      " << MasterData::getWalletName(data, r.getWalletId()) << '\n'
                  << "   Description: " << (r.getDescription().empty() ? Console::gray("(none)") : r.getDescription()) << '\n'
                  << "   From:        " << r.getStartDate().toString() << '\n'
                  << "   To:          " << (r.getHasEndDate() ? r.getEndDate().toString() : "no end date") << '\n';
        Console::separator();
    }

    bool add(Cli::AppState& app) {
        Console::clear();
        Console::title("NEW RECURRING TRANSACTION");
        Console::info("It is added automatically once a month, when you log in.");
        std::cout << "\n   1. Income   2. Expense   0. Cancel\n";
        int type = Console::readChoice("Type: ", 0, 2);
        if (type == 0) return false;

        RecurringTransaction item("", type == 1 ? TransactionType::INCOME : TransactionType::EXPENSE,
                                  "", 0, "", "", Date::today(), false, Date::today());
        if (!fillForm(app.data, item, false)) return false;
        printDetails(app.data, item);
        if (!Console::confirm("Save this recurring transaction?")) return false;

        std::string id = Recurring::addRecurring(app.data, item);
        if (id.empty()) {
            Console::error("Could not create: the source, category or wallet no longer exists, or a date is invalid.");
            Console::pause("Press Enter to continue...");
            return false;
        }
        Cli::finishAction(app, "Recurring transaction " + id + " created. It will be added from "
                               + Format::monthName(item.getStartDate().getMonth()) + " "
                               + std::to_string(item.getStartDate().getYear()) + " when you log in.");
        return true;
    }

    bool edit(Cli::AppState& app, int index) {
        RecurringTransaction item = app.data.recurrings[index];
        Console::clear();
        Console::title("EDIT RECURRING TRANSACTION " + item.getId());
        printDetails(app.data, item);
        Console::info("Press Enter to keep the value in [brackets].");
        if (!fillForm(app.data, item, true)) return false;
        printDetails(app.data, item);
        if (!Console::confirm("Save these changes?")) return false;

        if (!Recurring::updateRecurring(app.data, index, item)) {
            Console::error("Could not update: the source, category or wallet no longer exists, or a date is invalid.");
            Console::pause("Press Enter to continue...");
            return false;
        }
        Cli::finishAction(app, "Recurring transaction " + item.getId() + " updated.");
        return true;
    }

    bool remove(Cli::AppState& app, int index) {
        RecurringTransaction item = app.data.recurrings[index];
        Console::section("DELETE RECURRING TRANSACTION " + item.getId());
        printDetails(app.data, item);
        Console::info("It will no longer be added every month. Transactions already created are kept.");
        if (!Console::confirm("Delete it?")) return false;
        if (!Recurring::removeRecurring(app.data, index)) {
            Console::error("This recurring transaction no longer exists.");
            Console::pause("Press Enter to continue...");
            return false;
        }
        Cli::finishAction(app, "Recurring transaction " + item.getId() + " deleted.");
        return true;
    }
}

namespace Menus {

void recurring(Cli::AppState& app) {
    while (true) {
        Console::clear();
        Console::title("RECURRING TRANSACTIONS", "monthly");
        std::cout << '\n';
        printList(app.data);

        Console::section("OPTIONS");
        std::cout << "   1. Add   2. Edit   3. Delete   0. Back to Dashboard\n";
        Console::separator();
        int choice = Console::readChoice("Your choice: ", 0, 3);
        if (choice == 0) return;
        if (choice == 1) {
            if (add(app)) return;
            continue;
        }
        int n = app.data.recurrings.size();
        if (n == 0) {
            Console::error("There is nothing to choose.");
            Console::pause("Press Enter to continue...");
            continue;
        }
        int number = Console::readChoice("Recurring # (0 = cancel): ", 0, n);
        if (number == 0) continue;
        bool done = choice == 2 ? edit(app, number - 1) : remove(app, number - 1);
        if (done) return;
    }
}

}
