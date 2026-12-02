#include "cli/Cli.h"

#include <iostream>
#include <windows.h>
#include "Auth.h"
#include "Recurring.h"
#include "Storage.h"
#include "cli/Console.h"
#include "cli/Menus.h"

namespace {
    // Dashboard menu numbers (see Menus::dashboard).
    enum DashboardChoice {
        EXIT = 0, ADD_INCOME, ADD_EXPENSE, TRANSACTIONS, RECURRING,
        MASTER_DATA, STATISTICS, SETTINGS, LOG_OUT
    };
}

namespace Cli {

void login(AppState& app, int index) {
    const User& user = app.users[index];
    app.username = user.getUsername();
    app.nickname = user.getNickname();
    app.dataFile = Auth::dataFileFor(app.usersDir, app.username);

    app.data = FinanceData();
    Storage::load(app.data, app.dataFile);   // a new account has no file yet: it starts empty
    app.loggedIn = true;
    app.notice = "Welcome, " + app.nickname + "!";

    Date today = Date::today();
    int added = Recurring::generateDueTransactions(app.data, today);
    if (added > 0) {
        save(app);
        app.notice += " " + std::to_string(added) + " recurring transaction(s) were added for "
                      + today.toString().substr(3) + ".";
    }
}

void logout(AppState& app) {
    save(app);
    app.data = FinanceData();
    app.loggedIn = false;
    app.username = "";
    app.nickname = "";
    app.dataFile = "";
    app.notice = "You have been logged out.";
}

void save(AppState& app) {
    if (!app.loggedIn) return;
    if (!Storage::save(app.data, app.dataFile)) {
        app.warning = "Could not save to " + app.dataFile + ".";
    }
}

void finishAction(AppState& app, const std::string& message) {
    save(app);
    app.notice = message;
}

void run() {
    Console::init();

    AppState app;
    app.usersFile = Auth::USERS_FILE;
    app.usersDir = Auth::USERS_DIR;
    CreateDirectoryA("data", nullptr);
    CreateDirectoryA(app.usersDir.c_str(), nullptr);
    Auth::loadUsers(app.users, app.usersFile);

    try {
        while (true) {
            if (!app.loggedIn) {
                if (!Menus::welcome(app)) break;
                continue;
            }
            switch (Menus::dashboard(app)) {
                case ADD_INCOME:   Menus::addTransaction(app, true); break;
                case ADD_EXPENSE:  Menus::addTransaction(app, false); break;
                case TRANSACTIONS: Menus::transactions(app); break;
                case RECURRING:    Menus::recurring(app); break;
                case MASTER_DATA:  Menus::masterData(app); break;
                case STATISTICS:   Menus::statistics(app); break;
                case SETTINGS:     Menus::settings(app); break;
                case LOG_OUT:      logout(app); break;
                case EXIT:
                    save(app);
                    std::cout << "\nYour data has been saved. Goodbye!\n";
                    return;
            }
        }
    } catch (const Console::InputClosed&) {
        // Input ended (Ctrl+Z or end of a piped file): keep the data and stop.
        save(app);
        std::cout << "\nInput closed. Your data has been saved.\n";
        return;
    }
    std::cout << "\nGoodbye!\n";
}

}
