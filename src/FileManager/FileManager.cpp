#include "FileManager/FileManager.h"
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <set>
#include <sstream>

namespace fs = std::filesystem;
using json = nlohmann::json;

using namespace std;

string FileManager::userJsonPath() {
    return string(DATA_DIR) + "/" + USER_JSON_FILE;
}

string FileManager::studyLogJsonPath(const Uuid& userId) {
    return string(DATA_DIR) + "/study_logs_" + uuidToString(userId) + ".json";
}

string FileManager::studyLogJsonPathLegacy(const Uuid& userId) {
    return string(DATA_DIR) + "/study_log_" + uuidToString(userId) + ".json";
}

namespace {

bool ensureDataDir() {
    error_code ec;
    fs::create_directories(FileManager::DATA_DIR, ec);
    (void)ec;
    return true;
}

bool parseDateTime(const string& s, DateTime& out) {
    int y = 0, mo = 0, d = 0, h = 0, mi = 0, se = 0;
    if (sscanf(s.c_str(), "%d-%d-%d %d:%d:%d", &y, &mo, &d, &h, &mi, &se) != 6)
        return false;
    tm tmBuf{};
    tmBuf.tm_year = y - 1900;
    tmBuf.tm_mon = mo - 1;
    tmBuf.tm_mday = d;
    tmBuf.tm_hour = h;
    tmBuf.tm_min = mi;
    tmBuf.tm_sec = se;
    tmBuf.tm_isdst = -1;
    time_t tt = mktime(&tmBuf);
    if (tt == static_cast<time_t>(-1))
        return false;
    out.setTimeT(tt);
    return true;
}

Uuid readJsonId(const json& j, const char* key, const string& legacyScope) {
    if (!j.contains(key))
        return Uuid();
    const auto& v = j[key];
    if (v.is_string())
        return uuidFromString(v.get<string>());
    if (v.is_number_integer() || v.is_number_unsigned())
        return stableLegacyId(legacyScope + ":" + v.dump());
    return Uuid();
}

json wordToJson(const Word& w) {
    json j;
    j["id"] = uuidToString(w.getId());
    j["wordText"] = w.getWordText();
    j["pronunciation"] = w.getPronunciation();
    j["description"] = w.getDescription();
    j["meaning"] = w.getMeaning();
    j["example"] = w.getExample();
    j["collocation"] = w.getCollocation();
    j["relatedWords"] = w.getRelatedWords();
    j["note"] = w.getNote();
    return j;
}

Word wordFromJson(const json& j, const string& wordScope = "word") {
    if (!j.is_object())
        return Word();
    Uuid wid = readJsonId(j, "id", wordScope);
    auto rw = j.value("relatedWords", vector<string>{});
    return Word(wid, j.value("wordText", string{}), j.value("pronunciation", string{}),
                j.value("description", string{}), j.value("meaning", string{}),
                j.value("example", string{}), j.value("collocation", string{}), rw,
                j.value("note", string{}));
}

json flashcardToJson(const Flashcard& c) {
    json j;
    j["id"] = uuidToString(c.getId());
    j["easeFactor"] = c.getEaseFactor();
    j["interval"] = c.getInterval();
    j["repetitions"] = c.getRepetitions();
    j["nextReviewDate"] = c.getNextReviewDate().toString();
    j["word"] = wordToJson(c.getWord());
    return j;
}

Flashcard flashcardFromJson(const json& j, const string& legacyScope) {
    if (!j.is_object())
        return Flashcard();
    Uuid cid = readJsonId(j, "id", legacyScope);
    Word w;
    if (j.contains("word") && j["word"].is_object())
        w = wordFromJson(j["word"], legacyScope + "/word");
    else {
        string wt = j.value("wordText", j.value("word", string{}));
        if (!wt.empty())
            w = Word(wt, "", "", j.value("meaning", string{}), j.value("example", string{}),
                     "", vector<string>{}, "");
    }
    Flashcard c(cid, w);
    if (j.contains("easeFactor"))
        c.setEaseFactor(j["easeFactor"].get<double>());
    if (j.contains("interval"))
        c.setInterval(j["interval"].get<int>());
    if (j.contains("repetitions"))
        c.setRepetitions(j["repetitions"].get<int>());
    if (j.contains("nextReviewDate") && j["nextReviewDate"].is_string()) {
        DateTime next;
        if (parseDateTime(j["nextReviewDate"].get<string>(), next))
            c.setNextReviewDate(next);
    }
    return c;
}

json flashCardListToJson(const FlashCardList& L) {
    json j;
    j["id"] = uuidToString(L.getId());
    j["name"] = L.getName();
    j["description"] = L.getDescription();
    j["tags"] = json::array();
    for (const string& t : L.getTags())
        j["tags"].push_back(t);
    j["cards"] = json::array();
    for (const Flashcard& c : L.getCards())
        j["cards"].push_back(flashcardToJson(c));
    return j;
}

FlashCardList flashCardListFromJson(const json& j, const string& listScope) {
    if (!j.is_object())
        return FlashCardList();
    Uuid lid = readJsonId(j, "id", listScope);
    FlashCardList L(lid, j.value("name", string{}), j.value("description", string{}));
    if (j.contains("tags") && j["tags"].is_array()) {
        for (const auto& tj : j["tags"]) {
            if (tj.is_string()) {
                string t = tj.get<string>();
                if (!t.empty())
                    L.getTags().push_back(t);
            }
        }
    }
    if (j.contains("cards") && j["cards"].is_array()) {
        int ci = 0;
        for (const auto& cj : j["cards"]) {
            string cscope = listScope + "/card/" + to_string(ci++);
            L.getCards().push_back(flashcardFromJson(cj, cscope));
        }
    }
    return L;
}

json userToJson(const User& u) {
    json j;
    j["id"] = uuidToString(u.getId());
    j["name"] = u.getName();
    j["email"] = u.getEmail();
    j["password"] = u.getPassword();
    j["target"] = u.getTarget();
    j["estimatedLevel"] = u.getEstimatedLevel();
    j["streak"] = u.getStreak();
    j["flashCardLists"] = json::array();
    for (const FlashCardList& L : u.getFlashCardLists()) {
        json ref;
        ref["id"] = uuidToString(L.getId());
        ref["name"] = L.getName();
        j["flashCardLists"].push_back(ref);
    }
    return j;
}

User userFromJson(const json& j) {
    if (!j.is_object())
        return User();
    Uuid uid = readJsonId(j, "id", "user");
    User u(uid, j.value("name", string{}), j.value("email", string{}), j.value("password", string{}),
           j.value("target", string{}), j.value("streak", 0));
    string est = j.value("estimatedLevel", string{"Beginner"});
    if (est.empty())
        est = "Beginner";
    u.setEstimatedLevel(est);
    if (j.contains("flashCardLists") && j["flashCardLists"].is_array()) {
        int li = 0;
        for (const auto& lj : j["flashCardLists"]) {
            string scope = uuidToString(uid) + "/list/" + to_string(li++);
            if (!lj.is_object())
                continue;
            if (lj.contains("cards") && lj["cards"].is_array()) {
                u.getFlashCardLists().push_back(flashCardListFromJson(lj, scope));
            } else {
                Uuid lid = readJsonId(lj, "id", scope);
                string nm = lj.value("name", string{});
                u.getFlashCardLists().push_back(FlashCardList(lid, nm));
            }
        }
    }
    return u;
}

bool loadUserFlashCardListsBundleImpl(const Uuid& userId, vector<FlashCardList>& out) {
    out.clear();
    const string path = string(FileManager::DATA_DIR) + "/flash_card_list_" + uuidToString(userId) + ".json";
    ifstream in(path);
    if (!in)
        return false;
    try {
        json j;
        in >> j;
        if (!j.is_array())
            return false;
        if (j.empty())
            return true;
        if (j[0].is_string()) {
            int i = 0;
            for (const auto& el : j) {
                if (!el.is_string())
                    continue;
                const string name = el.get<string>();
                const string scope = uuidToString(userId) + "/bundle_name/" + to_string(i++);
                const Uuid lid = stableLegacyId(scope + ":" + name);
                out.emplace_back(lid, name);
            }
        } else {
            int i = 0;
            for (const auto& lj : j) {
                const string scope = uuidToString(userId) + "/bundle/" + to_string(i++);
                out.push_back(flashCardListFromJson(lj, scope));
            }
        }
        return true;
    } catch (...) {
        return false;
    }
}

json studyLogToJson(const StudyLog& L) {
    json j;
    j["id"] = uuidToString(L.getId());
    j["userId"] = uuidToString(L.getUserId());
    j["cardId"] = uuidToString(L.getCardId());
    j["card"] = flashcardToJson(L.getCard());
    j["date"] = L.getDate().toString();
    j["rating"] = L.getRating();
    j["responseTime"] = L.getResponseTime();
    return j;
}

StudyLog studyLogFromJson(const json& j) {
    if (!j.is_object())
        return StudyLog();
    Uuid lid = readJsonId(j, "id", "log");
    Uuid uid = readJsonId(j, "userId", "loguser");
    Uuid cid = readJsonId(j, "cardId", "logcard");
    if (uid.is_nil() && j.contains("user") && j["user"].is_object())
        uid = readJsonId(j["user"], "id", "nesteduser");

    DateTime dt = DateTime::now();
    if (j.contains("date") && j["date"].is_string()) {
        string ds = j["date"].get<string>();
        if (!ds.empty() && !parseDateTime(ds, dt))
            dt = DateTime::now();
    }
    User stubUser(uid, "", "", "", "", 0);

    Flashcard card;
    if (j.contains("card") && j["card"].is_object())
        card = flashcardFromJson(j["card"], "log_embed");
    else
        card = Flashcard(cid, Word());

    return StudyLog(lid, stubUser, card, dt, j.value("rating", string{}), j.value("responseTime", 0));
}

bool writeJsonFile(const string& path, const json& j) {
    error_code ec;
    fs::remove(path, ec);
    (void)ec;
    ofstream out(path);
    if (!out)
        return false;
    out << j.dump(4);
    out << "\n";
    return static_cast<bool>(out);
}

bool saveUserFlashCardListsBundleImpl(const Uuid& userId, const vector<FlashCardList>& lists) {
    if (!ensureDataDir())
        return false;
    json arr = json::array();
    for (const FlashCardList& L : lists)
        arr.push_back(flashCardListToJson(L));
    const string path = string(FileManager::DATA_DIR) + "/flash_card_list_" + uuidToString(userId) + ".json";
    return writeJsonFile(path, arr);
}

} // namespace

string FileManager::userFlashCardListsBundlePath(const Uuid& userId) {
    return string(DATA_DIR) + "/flash_card_list_" + uuidToString(userId) + ".json";
}

bool FileManager::loadUserFlashCardListsBundle(const Uuid& userId, vector<FlashCardList>& out) {
    return loadUserFlashCardListsBundleImpl(userId, out);
}

bool FileManager::saveUserFlashCardListsBundle(const Uuid& userId, const vector<FlashCardList>& lists) {
    return saveUserFlashCardListsBundleImpl(userId, lists);
}

bool FileManager::saveUsers(const vector<User>& users) {
    if (!ensureDataDir())
        return false;
    for (const User& u : users) {
        if (!saveUserFlashCardListsBundleImpl(u.getId(), u.getFlashCardLists()))
            return false;
    }
    json arr = json::array();
    for (const User& u : users)
        arr.push_back(userToJson(u));
    return writeJsonFile(userJsonPath(), arr);
}

bool FileManager::loadUsers(vector<User>& users) {
    users.clear();
    ifstream in(userJsonPath());
    if (!in)
        return true;
    try {
        json arr;
        in >> arr;
        if (!arr.is_array())
            return false;
        for (const auto& item : arr)
            users.push_back(userFromJson(item));
        return true;
    } catch (...) {
        return false;
    }
}

bool FileManager::saveStudyLogs(const Uuid& userId, const vector<StudyLog>& logs) {
    if (!ensureDataDir())
        return false;
    json arr = json::array();
    for (const StudyLog& L : logs)
        arr.push_back(studyLogToJson(L));
    return writeJsonFile(studyLogJsonPath(userId), arr);
}

bool FileManager::loadStudyLogs(const Uuid& userId, vector<StudyLog>& logs) {
    logs.clear();
    ifstream in(studyLogJsonPath(userId));
    if (!in) {
        in.clear();
        in.open(studyLogJsonPathLegacy(userId));
    }
    if (!in)
        return true;
    try {
        json arr;
        in >> arr;
        if (!arr.is_array())
            return false;
        for (const auto& item : arr)
            logs.push_back(studyLogFromJson(item));
        return true;
    } catch (...) {
        return false;
    }
}

bool FileManager::saveAll(const vector<User>& users, const vector<StudyLog>& studyLogs) {
    if (!saveUsers(users))
        return false;
    set<Uuid> userIds;
    for (const User& u : users)
        userIds.insert(u.getId());
    for (const StudyLog& L : studyLogs)
        userIds.insert(L.getUserId());
    for (const Uuid& uid : userIds) {
        vector<StudyLog> forUser;
        for (const StudyLog& L : studyLogs) {
            if (L.getUserId() == uid)
                forUser.push_back(L);
        }
        if (!saveStudyLogs(uid, forUser))
            return false;
    }
    return true;
}

bool FileManager::loadAll(vector<User>& users, vector<StudyLog>& studyLogs) {
    if (!loadUsers(users))
        return false;
    studyLogs.clear();
    for (const User& u : users) {
        vector<StudyLog> chunk;
        if (!loadStudyLogs(u.getId(), chunk))
            return false;
        studyLogs.insert(studyLogs.end(), chunk.begin(), chunk.end());
    }
    return true;
}
