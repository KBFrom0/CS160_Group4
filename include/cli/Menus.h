#ifndef CLI_MENUS_H
#define CLI_MENUS_H

#include <string>
#include "FinanceData.h"
#include "MasterData.h"
#include "Transactions.h"
#include "cli/Cli.h"

// One function per screen of the console version.
// A screen returns when the user goes back, or right after a function finished
// (then Cli::finishAction() was called and the Dashboard is shown again).
namespace Menus {
    // Get Started: log in / create account / forgot password.
    // Returns false when the user chooses Exit.
    bool welcome(Cli::AppState& app);

    // Draws the Dashboard and returns the menu choice.
    int dashboard(Cli::AppState& app);

    void addTransaction(Cli::AppState& app, bool isIncome);
    void transactions(Cli::AppState& app);
    void recurring(Cli::AppState& app);
    void masterData(Cli::AppState& app);
    void statistics(Cli::AppState& app);
    void settings(Cli::AppState& app);

    // ===== Shared helpers =====

    // Lets the user pick a category / source / wallet by number.
    // `id` is set on success. If `id` already holds a value, empty input keeps it.
    // Returns false if the list is empty or the user cancels (0).
    bool pickItem(const FinanceData& data, MasterData::Kind kind, std::string& id);
    std::string kindName(MasterData::Kind kind, bool plural = false);   // "wallet" / "wallets"

    // Table of transactions: "#  Date  Source/Category  Wallet  Amount  Description".
    void transactionHeader();
    void transactionRow(const FinanceData& data, const Transactions::TransactionRef& ref, int number);
}

#endif
