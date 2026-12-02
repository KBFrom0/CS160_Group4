#ifndef CLI_CLI_H
#define CLI_CLI_H

#include <string>
#include "DynamicArray.h"
#include "FinanceData.h"
#include "User.h"

// Console (CLI) version of the app. Uses the same logic modules and the same
// data files as the GUI, so an account works in both.
namespace Cli {
    struct AppState {
        FinanceData data;               // data of the logged-in account
        std::string dataFile;

        // Accounts
        DynamicArray<User> users;
        std::string usersFile;          // data/users.dat
        std::string usersDir;           // folder with one data file per account
        bool loggedIn = false;
        std::string username;
        std::string nickname;

        // Messages shown at the top of the next Dashboard / Welcome screen.
        std::string notice;
        std::string warning;
    };

    // Main loop: Welcome screen -> Dashboard -> menus, until the user exits.
    void run();

    // Opens the account users[index]: loads its data and adds this month's
    // recurring transactions.
    void login(AppState& app, int index);
    void logout(AppState& app);
    void save(AppState& app);
    // Call after a function finished successfully: saves and remembers the
    // message. The caller then returns, so the Dashboard is shown again
    // (required by the assignment).
    void finishAction(AppState& app, const std::string& message);
}

#endif
