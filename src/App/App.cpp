#include "App/App.h"
#include "DateTime/DateTime.h"
#include "Uuid/Uuid.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <limits>

using namespace std;

namespace {
/** YYYYMMDD in local time — for comparing calendar dates. */
int localCalendarKey(const DateTime& dt) {
    tm t = dt.getLocalTm();
    return (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday;
}

/** True if next review falls on today or an earlier calendar day (due by end of today). */
bool nextReviewOnOrBeforeToday(const DateTime& nextReview, const DateTime& now) {
    return localCalendarKey(nextReview) <= localCalendarKey(now);
}

/** Số thẻ có nextReviewDate (theo ngày local) trước hôm nay hoặc hôm nay — không tính ngày mai trở đi. */
int computeDailyReminderCounts(const User* me, const DateTime& now) {
    int n = 0;
    if (!me)
        return n;
    for (const FlashCardList& L : me->getFlashCardLists()) {
        for (const Flashcard& c : L.getCards()) {
            if (nextReviewOnOrBeforeToday(c.getNextReviewDate(), now))
                ++n;
        }
    }
    return n;
}

string trimAscii(const string& in) {
    size_t a = 0;
    while (a < in.size() && isspace(static_cast<unsigned char>(in[a])))
        ++a;
    size_t b = in.size();
    while (b > a && isspace(static_cast<unsigned char>(in[b - 1])))
        --b;
    return in.substr(a, b - a);
}

/** Trim + case-insensitive equality (ASCII). */
bool guessMatchesExpected(const string& guess, const string& expected) {
    string g = trimAscii(guess);
    string e = trimAscii(expected);
    if (g.size() != e.size())
        return false;
    for (size_t i = 0; i < g.size(); ++i) {
        if (tolower(static_cast<unsigned char>(g[i])) != tolower(static_cast<unsigned char>(e[i])))
            return false;
    }
    return true;
}

void pauseForEnter(const char* prompt = "\nPress Enter to continue...") {
    cout << prompt;
    cout.flush();
    cin.get();
}
} // namespace

App::App()
    : users(),
      studyLogs(),
      currentUser(nullptr),
      flashCardManagement(*this),
      flashCardListManagement(*this),
      userService(*this),
      wordManagement(*this) {}

User* App::getCurrentUser() { return currentUser; }

User* App::requireCurrentUser() {
    User* me = currentUser;
    if (!me)
        cout << "Not signed in.\n";
    return me;
}

void App::setCurrentUser(User* user) { currentUser = user; }

vector<User>& App::getUsers() { return users; }

User* App::getUserByEmail(const string& email) {
    for (User& u : users) {
        if (u.getEmail() == email)
            return &u;
    }
    return nullptr;
}

vector<StudyLog>& App::getStudyLogs() { return studyLogs; }

void App::saveData() { FileManager::saveAll(users, studyLogs); }

void App::loadUsers() {
    FileManager::loadAll(users, studyLogs);
    currentUser = nullptr;
}

void App::syncFlashCardListsFromUserBundle() {
    User* u = getCurrentUser();
    if (!u)
        return;
    vector<FlashCardList> loaded;
    if (FileManager::loadUserFlashCardListsBundle(u->getId(), loaded))
        u->getFlashCardLists() = std::move(loaded);
}

void App::cleanConsoleBeforeMenu() const {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void App::cleanConsoleBeforeLoginOrRegister() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void App::printMainMenu() {
    cleanConsoleBeforeMenu();
    cout << "\n===== MinLish =====\n";
    const User* me = getCurrentUser();
    if (me) {
        cout << "\n  +-----------------------------------------+\n";
        cout << "  | Signed in                        |\n";
        cout << "  +-----------------------------------------+\n";
        cout << "  | Name:    " << me->getName() << "\n";
        cout << "  | Email:   " << me->getEmail() << "\n";
        cout << "  | Target:  " << me->getTarget() << "\n";
        cout << "  | Level:   " << me->getEstimatedLevel() << "\n";
        cout << "  | Streak:  " << me->getStreak() << " day(s)\n";
        const int dueByToday = computeDailyReminderCounts(me, DateTime::now());
        cout << "  | Plan:    cards due (before today): " << dueByToday << "\n";
        cout << "  +-----------------------------------------+\n";
    }
    const User* menuUser = getCurrentUser();
    const bool showDailyMenu =
        menuUser && computeDailyReminderCounts(menuUser, DateTime::now()) > 0;
    const int menuShift = showDailyMenu ? 1 : 0;

    cout << "1. Flashcard list management (create / lists)\n";
    cout << "2. Flashcard management (add, study, update, delete card)\n";
    cout << "3. Word management (all lists - browse / search / detail)\n";
    if (showDailyMenu)
        cout << "4. Daily reminder (cards due before today)\n";
    cout << (4 + menuShift) << ". View my progress\n";
    cout << (5 + menuShift) << ". Dashboard\n";
    cout << (6 + menuShift) << ". User & account\n";
    cout << (7 + menuShift) << ". Logout\n";
    cout << "0. Exit\n";
    cout << "Choice: ";
}

void App::menuFlashcardListManagement() {
    flashCardListManagement.menuFlashcardListManagement();
}

void App::menuFlashcardManagement() {
    flashCardManagement.menuFlashcardManagement();
}

void App::menuWordManagement() {
    wordManagement.menuWordManagement();
}

void App::menuDailyReminder() {
    User* me = requireCurrentUser();
    if (!me)
        return;
    cleanConsoleBeforeMenu();
    vector<FlashCardList>& lists = me->getFlashCardLists();
    if (lists.empty()) {
        cout << "No flash card lists yet. Create one first.\n";
        return;
    }
    const DateTime now = DateTime::now();
    const int dueCount = computeDailyReminderCounts(me, now);

    cout << "\n===== Daily reminder =====\n";
    cout << "Cards due (next review date before today): " << dueCount << "\n";
    cout << "-------------------------------------------\n";

    if (dueCount == 0) {
        cout << "No cards due.\n";
        pauseForEnter();
        return;
    }
    cout << "Session: meaning -> type word -> full entry -> rate (Again/Hard/Good/Easy).\n\n";

    int done = 0;
    for (FlashCardList& L : lists) {
        for (Flashcard& card : L.getCards()) {
            if (!nextReviewOnOrBeforeToday(card.getNextReviewDate(), now))
                continue;

            ++done;
            Word& w = card.getWord();
            cout << "\n---  List \"" << L.getName() << "\"" << "  --- (" << done << " / " << dueCount << ")" << endl;
            if (w.getMeaning().empty())
                cout << "Meaning: (not set - type the headword you remember)\n";
            else
                cout << "Meaning: " << w.getMeaning() << "\n";
            cout << "Your answer (word spelling): ";
            string guess;
            getline(cin, guess);

            const bool correct = guessMatchesExpected(guess, w.getWordText());
            if (correct)
                cout << "Correct.\n";
            else
                cout << "Not quite. Expected: \"" << w.getWordText() << "\"\n";

            cout << "\n--- Full word entry ---\n";
            w.displayWord();

            cout << "\nHow hard was that for you? (0 Again, 1 Hard, 2 Good, 3 Easy): ";
            int q = 2;
            if (!(cin >> q) || q < 0 || q > 3) {
                cin.clear();
                cin.ignore(10000, '\n');
                q = 2;
            } else
                cin.ignore(10000, '\n');

            card.updateStats(q);
            studyLogs.push_back(
                StudyLog(makeUuid(), *me, card, DateTime::now(), me->ratingLabelForQuality(q), 0));
        }
    }

    FileManager::saveUserFlashCardListsBundle(me->getId(), lists);
    vector<StudyLog> logsForUser;
    for (const StudyLog& L : studyLogs) {
        if (L.getUserId() == me->getId())
            logsForUser.push_back(L);
    }
    FileManager::saveStudyLogs(me->getId(), logsForUser);

    me->recalculateEstimatedLevel(studyLogs);
    FileManager::saveUsers(users);

    cout << "\nDaily reminder finished: " << dueCount << " card(s) in queue completed. Next review dates updated; progress saved.\n";
}

void App::menuViewProgress() {
    User* me = requireCurrentUser();
    if (!me)
        return;
    cleanConsoleBeforeMenu();
    me->viewProgress(studyLogs);
    pauseForEnter();
}

void App::menuDashboard() {
    User* me = requireCurrentUser();
    if (!me)
        return;
    cleanConsoleBeforeMenu();
    me->showDashboard(studyLogs);
    pauseForEnter();
}

void App::menuExit() {
    saveData();
    cout << "Bye.\n";
}

void App::run() {
    loadUsers();

    int choice = -1;
    while (choice != 0) {
        if (!getCurrentUser())
            userService.requireLogin();

        bool showedDuePrompt = false;
        while (getCurrentUser()) {
            if (!showedDuePrompt) {
                showedDuePrompt = true;
                User* me = getCurrentUser();
                const int dueCount = computeDailyReminderCounts(me, DateTime::now());
                if (dueCount > 0) {
                    cleanConsoleBeforeMenu();
                    cout << "\n===== Review reminder =====\n";
                    cout << "You have " << dueCount << " card(s) due (next review before today).\n";
                    cout << "Would you like to study now?\n";
                    cout << "1. Yes (daily reminder)\n";
                    cout << "2. No (main menu)\n";
                    int dueChoice = 0;
                    while (dueChoice != 1 && dueChoice != 2) {
                        cout << "Choice: ";
                        if (!(cin >> dueChoice)) {
                            cin.clear();
                            cin.ignore(numeric_limits<streamsize>::max(), '\n');
                            continue;
                        }
                        cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    }
                    if (dueChoice == 1) {
                        menuDailyReminder();
                    }
                }
            }
            printMainMenu();
            if (!(cin >> choice)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                continue;
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            if (choice == 0) {
                menuExit();
                return;
            }
            cleanConsoleBeforeMenu();
            const bool showDailyMenu =
                computeDailyReminderCounts(getCurrentUser(), DateTime::now()) > 0;
            if (showDailyMenu) {
                if (choice == 1) {
                    menuFlashcardListManagement();
                } else if (choice == 2) {
                    menuFlashcardManagement();
                } else if (choice == 3) {
                    menuWordManagement();
                } else if (choice == 4) {
                    menuDailyReminder();
                } else if (choice == 5) {
                    menuViewProgress();
                } else if (choice == 6) {
                    menuDashboard();
                } else if (choice == 7) {
                    userService.menuUserAccount();
                } else if (choice == 8) {
                    userService.menuLogout();
                } else
                    cout << "Unknown option.\n";
            } else {
                if (choice == 1) {
                    menuFlashcardListManagement();
                } else if (choice == 2) {
                    menuFlashcardManagement();
                } else if (choice == 3) {
                    menuWordManagement();
                } else if (choice == 4) {
                    menuViewProgress();
                } else if (choice == 5) {
                    menuDashboard();
                } else if (choice == 6) {
                    userService.menuUserAccount();
                } else if (choice == 7) {
                    userService.menuLogout();
                } else
                    cout << "Unknown option.\n";
            }
        }
    }
}
