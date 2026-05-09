#include "UserService/UserService.h"
#include "App/App.h"
#include "FileManager/FileManager.h"
#include "Uuid/Uuid.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <limits>
#include <string>
#include <system_error>

namespace fs = std::filesystem;
using namespace std;

namespace {
constexpr const char kAdminEmail[] = "admin@gmail.com";

void pauseForEnter(const char* prompt = "\nPress Enter to continue...") {
    cout << prompt;
    cout.flush();
    cin.get();
}
} // namespace

UserService::UserService(App& app) : app(app) {}

void UserService::printCurrentUserInfo() const {
    const User* u = app.getCurrentUser();
    if (!u)
        return;
    cout << "\n--- Current user ---\n";
    cout << "  Name:     " << u->getName() << "\n";
    cout << "  Email:    " << u->getEmail() << "\n";
    cout << "  Target:   " << u->getTarget() << "\n";
    cout << "  Level:    " << u->getEstimatedLevel() << " (Beginner / Intermediate / Advanced)\n";
    cout << "  Streak:   " << u->getStreak() << " day(s)\n";
    cout << "  Lists:    " << u->getFlashCardLists().size() << " flash card list(s)\n";
    cout << "--------------------\n";
    pauseForEnter();
}

void UserService::requireLogin() {
    bool signInFailedBefore = false;
    bool registerFailedBefore = false;
    while (!app.getCurrentUser()) {
        app.cleanConsoleBeforeLoginOrRegister();

        if (app.users.empty()) {
            cout << "\n===== Sign in =====\n";
            cout << "You are not signed in.\n";
            cout << "There are no accounts in the system yet.\n";
            cout << "Please register first to create your account.\n";
            const size_t before = app.users.size();
            menuRegister();
            if (app.users.size() > before) {
                app.setCurrentUser(app.getUserByEmail(app.users.back().getEmail()));
                if (app.getCurrentUser()) {
                    app.syncFlashCardListsFromUserBundle();
                    cout << "You are now signed in with your new account.\n";
                    printCurrentUserInfo();
                }
            }
            continue;
        }

        if (signInFailedBefore)
           {
            cout << "Sign-in failed. Check your email and password, or register if you do not have an account yet.\n";
            signInFailedBefore = false;
           }
        if (registerFailedBefore)
            {
                cout << "Register failed. Email may already exist, please try another email.\n";
                registerFailedBefore = false;
            }
        cout << "\n===== Sign in =====\n";
        cout << "You are not signed in.\n";
        cout << "Do you already have an account?\n";
        cout << "1. Yes - sign in with email and password\n";
        cout << "2. No - register a new account\n";
        cout << "0. Exit\n";
        cout << "Choice: ";
        int mode = 0;
        if (!(cin >> mode)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
      
        if (mode == 0) {
            cout << "Exiting application...\n";
            exit(0);
        }

        if (mode == 2) {
            const size_t before = app.users.size();
            menuRegister();
            if (app.users.size() > before) {
                registerFailedBefore = false;
                app.setCurrentUser(app.getUserByEmail(app.users.back().getEmail()));
                if (app.getCurrentUser()) {
                    app.syncFlashCardListsFromUserBundle();
                    cout << "You are now signed in with your new account.\n";
                    printCurrentUserInfo();
                }
            } else {
                registerFailedBefore = true;
            }
            continue;
        }
        if (mode != 1) {
            cout << "Please choose 0, 1 or 2.\n";
            continue;
        }

        string email, pass;
        cout << "Email: ";
        getline(cin, email);
        //email = "long@gmail.com"; // for testing
        cout << "Password: ";
        getline(cin, pass);
        //pass = "123456"; // for testing
        User* u = app.getUserByEmail(email);
        if (u && u->getPassword() == pass) {
            signInFailedBefore = false;
            registerFailedBefore = false;
            app.setCurrentUser(u);
            app.syncFlashCardListsFromUserBundle();
            cout << "Welcome back!\n";
            printCurrentUserInfo();
        } else {
            signInFailedBefore = true;
        }
    }
}

bool UserService::isCurrentUserAdmin() const {
    return app.currentUser && app.currentUser->getEmail() == kAdminEmail;
}

void UserService::menuRegister() {
    app.cleanConsoleBeforeLoginOrRegister();
    string name, email, pass, target;
    cout << "Name: ";
    getline(cin >> ws, name);
    cout << "Email: ";
    getline(cin, email);
    cout << "Password: ";
    getline(cin, pass);
    cout << "Target (e.g. IELTS): ";
    getline(cin, target);
    if (app.getUserByEmail(email)) {
        cout << "Email already used.\n";
        return;
    }
    app.users.push_back(User(makeUuid(), name, email, pass, target, 0));

    FileManager::saveUsers(app.users);
    cout << "Account created. Level starts at Beginner; it updates after you study.\n";
}

void UserService::menuLogout() {
    app.setCurrentUser(nullptr);
    cout << "Logged out.\n";
}

void UserService::menuUserAccount() {
    int sub = -1;
    while (sub != 0) {
        app.cleanConsoleBeforeMenu();
        cout << "\n===== User & account =====\n";
        cout << "1. View my profile\n";
        if (isCurrentUserAdmin())
            cout << "2. Manage users (admin)\n";
        cout << "0. Back\n";
        cout << "Choice: ";
        if (!(cin >> sub)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (sub == 0)
            break;
        if (sub == 1)
            printCurrentUserInfo();
        else if (sub == 2 && isCurrentUserAdmin())
            menuUserManagement();
        else
            cout << "Unknown option.\n";
    }
}

void UserService::printUserList(bool includeAdmin) const {
    app.cleanConsoleBeforeMenu();
    int shown = 0;
    for (const User& u : app.users) {
        if (!includeAdmin && u.getEmail() == kAdminEmail)
            continue;
        cout << "  - " << u.getName() << " <" << u.getEmail() << "> | id " << uuidToString(u.getId()) << "\n";
        shown++;
    }
    if (shown == 0)
        cout << "  (no users in this view)\n";
    else
        cout << "Total: " << shown << " user(s)\n";
}

void UserService::menuAdminAddUser() {
    app.cleanConsoleBeforeMenu();
    string name, email, pass, target;
    cout << "Name: ";
    getline(cin, name);
    cout << "Email: ";
    getline(cin, email);
    cout << "Password: ";
    getline(cin, pass);
    cout << "Target (e.g. IELTS): ";
    getline(cin, target);
    if (app.getUserByEmail(email)) {
        cout << "Email already used.\n";
        return;
    }
    app.users.push_back(User(makeUuid(), name, email, pass, target, 0));
    FileManager::saveUsers(app.users);
    cout << "User added (level Beginner until they study).\n";
}

void UserService::menuUserManagement() {
    if (!isCurrentUserAdmin()) {
        cout << "Only " << kAdminEmail << " can access user management.\n";
        return;
    }
    int sub = -1;
    while (sub != 0) {
        cout << "\n===== User management (admin) =====\n";
        cout << "1. List users (default: hide " << kAdminEmail << ")\n";
        cout << "2. List all users (including admin)\n";
        cout << "3. Remove user by email\n";
        cout << "4. Add user\n";
        cout << "0. Back\n";
        cout << "Choice: ";
        if (!(cin >> sub)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (sub == 0)
            break;
        if (sub == 1) {
            printUserList(false);
        } else if (sub == 2) {
            printUserList(true);
        } else if (sub == 3) {
            string email;
            cout << "Email to remove: ";
            getline(cin, email);
            if (email == kAdminEmail) {
                cout << "Cannot remove " << kAdminEmail << ".\n";
                continue;
            }
            User* victim = app.getUserByEmail(email);
            if (!victim) {
                cout << "No user with that email.\n";
                continue;
            }
            const Uuid victimId = victim->getId();
            const string reloginEmail = app.currentUser ? app.currentUser->getEmail() : string();

            app.studyLogs.erase(remove_if(app.studyLogs.begin(), app.studyLogs.end(),
                                           [&](const StudyLog& L) { return L.getUserId() == victimId; }),
                                 app.studyLogs.end());

            error_code ec;
            fs::remove(FileManager::studyLogJsonPath(victimId), ec);
            fs::remove(FileManager::studyLogJsonPathLegacy(victimId), ec);
            (void)ec;

            app.users.erase(remove_if(app.users.begin(), app.users.end(),
                                       [&](const User& u) { return u.getEmail() == email; }),
                             app.users.end());

            app.currentUser = app.getUserByEmail(reloginEmail);

            FileManager::saveUsers(app.users);
            cout << "User removed.\n";
            if (!app.currentUser)
                cout << "Session ended (signed-in account was removed).\n";
        } else if (sub == 4) {
            menuAdminAddUser();
        } else {
            cout << "Unknown option.\n";
        }
    }
}
