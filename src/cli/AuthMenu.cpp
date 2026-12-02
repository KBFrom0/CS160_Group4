#include "cli/Menus.h"

#include <iostream>
#include "Auth.h"
#include "cli/Console.h"

namespace {
    void logIn(Cli::AppState& app) {
        Console::section("LOG IN");
        std::string username = Console::readLine("Username: ");
        std::string password = Console::readPassword("Password: ");
        std::string message;
        int index = Auth::login(app.users, username, password, message);
        if (index == -1) {
            app.warning = message;
            return;
        }
        Cli::login(app, index);
    }

    void createAccount(Cli::AppState& app) {
        Console::section("CREATE ACCOUNT");
        Console::info("Your data is kept separately for each account.");
        std::string nickname = Console::readLine("Nickname (shown as \"Hello, ...\"): ");
        std::string username = Console::readLine("Username (3-20 letters, digits, _ or .): ");
        std::string password = Console::readPassword("Password (at least 6 characters): ");
        std::string confirm = Console::readPassword("Confirm password: ");

        std::string message;
        if (!Auth::registerUser(app.users, username, nickname, password, confirm, message)) {
            app.warning = message;
            return;
        }
        if (!Auth::saveUsers(app.users, app.usersFile)) {
            app.users.removeAt(app.users.size() - 1);
            app.warning = "Could not save the account to " + app.usersFile + ".";
            return;
        }
        Cli::login(app, app.users.size() - 1);
    }

    void resetPassword(Cli::AppState& app) {
        Console::section("RESET PASSWORD");
        Console::info("Enter your username and the nickname of the account, then choose a new password.");
        std::string username = Console::readLine("Username: ");
        std::string nickname = Console::readLine("Nickname: ");
        std::string password = Console::readPassword("New password (at least 6 characters): ");
        std::string confirm = Console::readPassword("Confirm new password: ");

        DynamicArray<User> backup = app.users;
        std::string message;
        if (!Auth::resetPassword(app.users, username, nickname, password, confirm, message)) {
            app.warning = message;
            return;
        }
        if (!Auth::saveUsers(app.users, app.usersFile)) {
            app.users = backup;
            app.warning = "Could not save the new password to " + app.usersFile + ".";
            return;
        }
        app.notice = "Password changed. Please log in.";
    }
}

namespace Menus {

bool welcome(Cli::AppState& app) {
    Console::clear();
    Console::title("PERSONAL FINANCE MANAGER", "CS160 - Group 4");
    std::cout << " Manage your income, expenses, wallets and monthly recurring items.\n";
    if (!app.notice.empty()) Console::success(app.notice);
    if (!app.warning.empty()) Console::error(app.warning);
    app.notice = "";
    app.warning = "";

    Console::section("GET STARTED");
    std::cout << "   1. Log in\n"
              << "   2. Create account\n"
              << "   3. Forgot password\n"
              << "   0. Exit\n";
    Console::separator();
    switch (Console::readChoice("Your choice: ", 0, 3)) {
        case 1: logIn(app); break;
        case 2: createAccount(app); break;
        case 3: resetPassword(app); break;
        default: return false;
    }
    return true;
}

}
