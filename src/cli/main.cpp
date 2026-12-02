// Entry point of the console (CLI) version: bin\PersonalFinanceManagerCLI.exe
// The window (GUI) version starts from src/main.cpp instead.
//
// Accounts are kept in data/users.dat, each account's data in data/users/<username>.dat
// (the same files as the GUI version).
#include <string>
#include <windows.h>
#include "cli/Cli.h"

namespace {
    // Run from the project folder so "data/" is found,
    // whether the exe is started from bin\ or from the project root.
    void useProjectFolder() {
        char path[MAX_PATH];
        DWORD length = GetModuleFileNameA(nullptr, path, MAX_PATH);
        if (length == 0 || length >= MAX_PATH) return;
        std::string dir(path);
        dir = dir.substr(0, dir.find_last_of("\\/"));
        for (int i = 0; i < 2; i++) {
            if (GetFileAttributesA((dir + "\\assets").c_str()) != INVALID_FILE_ATTRIBUTES) {
                SetCurrentDirectoryA(dir.c_str());
                return;
            }
            dir = dir.substr(0, dir.find_last_of("\\/"));
        }
    }
}

int main() {
    useProjectFolder();
    Cli::run();
    return 0;
}
