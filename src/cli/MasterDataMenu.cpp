#include "cli/Menus.h"

#include <iostream>
#include "Balance.h"
#include "Format.h"
#include "cli/Console.h"

using MasterData::Kind;

namespace {
    bool isInUse(const FinanceData& data, Kind kind, const std::string& id) {
        switch (kind) {
            case Kind::CATEGORY: return MasterData::isCategoryInUse(data, id);
            case Kind::SOURCE:   return MasterData::isSourceInUse(data, id);
            default:             return MasterData::isWalletInUse(data, id);
        }
    }

    std::string upper(std::string text) {
        for (size_t i = 0; i < text.size(); i++) {
            if (text[i] >= 'a' && text[i] <= 'z') text[i] = (char)(text[i] - 'a' + 'A');
        }
        return text;
    }

    void printList(const FinanceData& data, Kind kind) {
        int n = MasterData::count(data, kind);
        if (n == 0) {
            std::cout << Console::gray("   No " + Menus::kindName(kind, true) + " yet.") << '\n';
            return;
        }
        std::string header = Console::padLeft("#", 4) + " " + Console::padRight("ID", 8) + Console::padRight("Name", 30)
                           + (kind == Kind::WALLET ? Console::padLeft("Balance", 16) + "  " : "") + "In use";
        std::cout << Console::gray(header) << '\n';
        Console::separator();
        for (int i = 0; i < n; i++) {
            std::string id = MasterData::idAt(data, kind, i);
            std::cout << Console::padLeft(std::to_string(i + 1), 4) << ' ' << Console::padRight(id, 8)
                      << Console::padRight(MasterData::nameAt(data, kind, i), 30);
            if (kind == Kind::WALLET) {
                std::cout << Console::padLeft(Format::money(Balance::walletBalance(data, id)), 16) << "  ";
            }
            std::cout << (isInUse(data, kind, id) ? "yes" : Console::gray("no")) << '\n';
        }
    }

    // Shows one list with add / rename / delete. Returns true when a change
    // was saved (the Dashboard is shown next).
    bool manage(Cli::AppState& app, Kind kind) {
        while (true) {
            FinanceData& data = app.data;
            Console::clear();
            Console::title("MASTER DATA - " + upper(Menus::kindName(kind, true)));
            std::cout << '\n';
            printList(data, kind);

            Console::section("OPTIONS");
            std::cout << "   1. Add   2. Rename   3. Delete   0. Back\n";
            Console::separator();
            int choice = Console::readChoice("Your choice: ", 0, 3);
            if (choice == 0) return false;

            std::string message;
            if (choice == 1) {
                std::string name = Console::readLine("Name of the new " + Menus::kindName(kind) + " (empty = cancel): ");
                if (name.empty()) continue;
                if (MasterData::addItem(data, kind, name, message)) {
                    int last = MasterData::count(data, kind) - 1;
                    Cli::finishAction(app, "Added " + Menus::kindName(kind) + " \"" + name + "\" ("
                                           + MasterData::idAt(data, kind, last) + ").");
                    return true;
                }
                Console::error(message);
                Console::pause("Press Enter to continue...");
                continue;
            }

            int n = MasterData::count(data, kind);
            if (n == 0) {
                Console::error("There is nothing to choose.");
                Console::pause("Press Enter to continue...");
                continue;
            }
            int number = Console::readChoice("# (0 = cancel): ", 0, n);
            if (number == 0) continue;
            std::string id = MasterData::idAt(data, kind, number - 1);
            std::string oldName = MasterData::nameAt(data, kind, number - 1);

            if (choice == 2) {
                std::string name = Console::readLine("New name for \"" + oldName + "\" (empty = cancel): ");
                if (name.empty()) continue;
                if (MasterData::renameItem(data, kind, id, name, message)) {
                    Cli::finishAction(app, "Renamed \"" + oldName + "\" to \"" + name + "\".");
                    return true;
                }
            } else {
                if (isInUse(data, kind, id)) {
                    Console::error("\"" + oldName + "\" is used by transactions or recurring items, so it cannot be deleted.");
                    Console::pause("Press Enter to continue...");
                    continue;
                }
                if (!Console::confirm("Delete \"" + oldName + "\"?")) continue;
                if (MasterData::removeItem(data, kind, id, message)) {
                    Cli::finishAction(app, "Deleted " + Menus::kindName(kind) + " \"" + oldName + "\".");
                    return true;
                }
            }
            Console::error(message);
            Console::pause("Press Enter to continue...");
        }
    }
}

namespace Menus {

void masterData(Cli::AppState& app) {
    while (true) {
        const FinanceData& data = app.data;
        Console::clear();
        Console::title("MASTER DATA");
        std::cout << " Shared lists used when entering transactions.\n\n";
        std::cout << "   " << Console::padRight("1. Expense categories (" + std::to_string(data.categories.size()) + ")", 30)
                  << Console::gray("e.g. Food, Rent, Transportation") << '\n'
                  << "   " << Console::padRight("2. Income sources (" + std::to_string(data.sources.size()) + ")", 30)
                  << Console::gray("e.g. Salary, Bonus, Savings interest") << '\n'
                  << "   " << Console::padRight("3. Wallets (" + std::to_string(data.wallets.size()) + ")", 30)
                  << Console::gray("e.g. Cash, Bank account, Credit card") << '\n'
                  << "   0. Back to Dashboard\n";
        Console::separator();
        int choice = Console::readChoice("Your choice: ", 0, 3);
        if (choice == 0) return;
        Kind kind = choice == 1 ? Kind::CATEGORY : choice == 2 ? Kind::SOURCE : Kind::WALLET;
        if (manage(app, kind)) return;
    }
}

}
