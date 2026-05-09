#ifndef APP_H
#define APP_H

#include "FlashCardListManagement/FlashCardListManagement.h"
#include "FlashCardManagement/FlashCardManagement.h"
#include "UserService/UserService.h"
#include "WordManagement/WordManagement.h"
#include "FileManager/FileManager.h"
#include "StudyLog/StudyLog.h"
#include "User/User.h"
#include "Word/Word.h"
#include <string>
#include <vector>

using namespace std;

class App {
    friend class FlashCardListManagement;
    friend class FlashCardManagement;
    friend class UserService;
    friend class WordManagement;

private:
    vector<User> users;
    vector<StudyLog> studyLogs;
    User* currentUser = nullptr;
    
    FlashCardManagement flashCardManagement;
    FlashCardListManagement flashCardListManagement;
    UserService userService;
    WordManagement wordManagement;

    /** nullptr if not signed in (prints message). */
    User* requireCurrentUser();

    void syncFlashCardListsFromUserBundle();
    void printMainMenu();
    void cleanConsoleBeforeMenu() const;
    void cleanConsoleBeforeLoginOrRegister();

    void menuFlashcardListManagement();
    void menuFlashcardManagement();
    void menuDailyReminder();
    void menuViewProgress();
    void menuDashboard();
    void menuWordManagement();
    void menuExit();

public:
    App();
    User* getCurrentUser();
    void setCurrentUser(User* user);
    User* getUserByEmail(const string& email);
    vector<User>& getUsers();
    vector<StudyLog>& getStudyLogs();

    void saveData();
    void loadUsers();

    void run();
};

#endif
