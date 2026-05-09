#ifndef STUDYLOG_H
#define STUDYLOG_H

#include "DateTime/DateTime.h"
#include "Uuid/Uuid.h"
#include "User/User.h"
#include "Flashcard/Flashcard.h"
#include <string>

using namespace std;

class StudyLog {
private:
    Uuid id;
    User user;
    Flashcard card;
    DateTime date;
    string rating;
    int responseTime;

public:
    StudyLog();
    StudyLog(const Uuid& logId, const User& user, const Flashcard& card, const DateTime& date, const string& rating,
             int responseTime);

    const Uuid& getId() const;
    const User& getUser() const;
    const Flashcard& getCard() const;
    const Uuid& getUserId() const;
    const Uuid& getCardId() const;
    const DateTime& getDate() const;
    const string& getRating() const;
    int getResponseTime() const;
};

#endif
