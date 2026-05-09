#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include "StudyLog/StudyLog.h"
#include "User/User.h"
#include "Uuid/Uuid.h"
#include <string>
#include <vector>

using namespace std;

class FileManager {
public:
    static constexpr const char* DATA_DIR = "data";
    static constexpr const char* USER_JSON_FILE = "user.json";

    static string userJsonPath();
    static string studyLogJsonPath(const Uuid& userId);
    
    static string studyLogJsonPathLegacy(const Uuid& userId);
    static string userFlashCardListsBundlePath(const Uuid& userId);
    static bool loadUserFlashCardListsBundle(const Uuid& userId, vector<FlashCardList>& out);
    static bool saveUserFlashCardListsBundle(const Uuid& userId, const vector<FlashCardList>& lists);

    static bool saveUsers(const vector<User>& users);
    static bool loadUsers(vector<User>& users);
    static bool saveStudyLogs(const Uuid& userId, const vector<StudyLog>& logs);
    static bool loadStudyLogs(const Uuid& userId, vector<StudyLog>& logs);

    static bool saveAll(const vector<User>& users, const vector<StudyLog>& studyLogs);
    static bool loadAll(vector<User>& users, vector<StudyLog>& studyLogs);
};

#endif
