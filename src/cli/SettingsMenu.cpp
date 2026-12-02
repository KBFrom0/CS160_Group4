#include "cli/Menus.h"

#include <iostream>
#include "Auth.h"
#include "cli/Console.h"

namespace {
    // Returns true when the password was changed (the Dashboard is shown next).
    bool changePassword(Cli::AppState& app) {
        Console::section("CHANGE PASSWORD");
        std::string current = Console::readPassword("Current password: ");
        std::string password = Console::readPassword("New password (at least 6 characters): ");
        std::string confirm = Console::readPassword("Confirm new password: ");

        int index = Auth::findUser(app.users, app.username);
        DynamicArray<User> backup = app.users;
        std::string message;
        if (!Auth::changePassword(app.users, index, current, password, confirm, message)) {
            Console::error(message);
            Console::pause("Press Enter to continue...");
            return false;
        }
        if (!Auth::saveUsers(app.users, app.usersFile)) {
            app.users = backup;
            Console::error("Could not save the new password to " + app.usersFile + ".");
            Console::pause("Press Enter to continue...");
            return false;
        }
        Cli::finishAction(app, "Password changed.");
        return true;
    }
}

namespace Menus {

void settings(Cli::AppState& app) {
    while (true) {
        const FinanceData& data = app.data;
        Console::clear();
        Console::title("SETTINGS");

        Console::section("ACCOUNT");
        std::cout << "   Nickname:   " << app.nickname << '\n'
                  << "   Username:   " << app.username << '\n';

        Console::section("DATA");
        std::cout << "   Data file:  " << app.dataFile << " (binary, saved after every change)\n"
                  << "   Accounts:   " << app.usersFile << '\n'
                  << "   Contents:   " << data.wallets.size() << " wallet(s), " << data.categories.size()
                  << " categories, " << data.sources.size() << " sources, " << data.incomes.size()
                  << " incomes, " << data.expenses.size() << " expenses, " << data.recurrings.size()
                  << " recurring\n";

        Console::section("ABOUT");
        std::cout << "   Personal Finance Manager - CS160 Final project, Group 4, FIT VNU-HCMUS\n"
                  << "   Console version. The window version (bin\\PersonalFinanceManager.exe) uses the same data.\n";

        Console::section("OPTIONS");
        std::cout << "   1. Change password   0. Back to Dashboard\n";
        Console::separator();
        if (Console::readChoice("Your choice: ", 0, 1) == 0) return;
        if (changePassword(app)) return;
    }
}

}
