#ifndef USER_H
#define USER_H

#include "FlashCardList/FlashCardList.h"
#include "Uuid/Uuid.h"
#include <string>
#include <vector>

using namespace std;

class StudyLog;

class User {
private:
    Uuid id;
    string name;
    string email;
    string password;
    string target;
    string estimatedLevel;
    int streak;
    vector<FlashCardList> flashCardLists;

public:
    User();
    User(const Uuid& userId, const string& name, const string& email, const string& password,
         const string& target, int streak);

    const Uuid& getId() const;
    void setId(const Uuid& value);
    const string& getName() const;
    void setName(const string& value);
    const string& getEmail() const;
    void setEmail(const string& value);
    const string& getPassword() const;
    void setPassword(const string& value);
    const string& getTarget() const;
    void setTarget(const string& value);
    const string& getEstimatedLevel() const;
    void setEstimatedLevel(const string& value);
    void recalculateEstimatedLevel(const vector<StudyLog>& logs);
    int getStreak() const;
    void setStreak(int value);

    vector<FlashCardList>& getFlashCardLists();
    const vector<FlashCardList>& getFlashCardLists() const;

    FlashCardList* findFlashCardList(const Uuid& listId);

    string ratingLabelForQuality(int quality) const;
    double retentionRatePercent(const vector<StudyLog>& logs) const;
    string formatDailyProgressSummary(const vector<StudyLog>& logs, const DateTime& day) const;

    void viewProgress(const vector<StudyLog>& logs) const;
    void showDashboard(const vector<StudyLog>& logs) const;
    void study(FlashCardList& flashCardList, vector<StudyLog>& studyLogs, bool announceIfNoDue = true);
};

#include "StudyLog/StudyLog.h"

#endif
