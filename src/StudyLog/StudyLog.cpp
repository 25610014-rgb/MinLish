#include "StudyLog/StudyLog.h"

StudyLog::StudyLog()
    : id(), user(), card(), date(), rating(""), responseTime(0) {
}

StudyLog::StudyLog(const Uuid& logId, const User& user, const Flashcard& card, const DateTime& date,
                   const string& rating, int responseTime)
    : id(logId), user(user), card(card), date(date), rating(rating), responseTime(responseTime) {
}

const Uuid& StudyLog::getId() const {
    return id;
}

const User& StudyLog::getUser() const {
    return user;
}

const Flashcard& StudyLog::getCard() const {
    return card;
}

const Uuid& StudyLog::getUserId() const {
    return user.getId();
}

const Uuid& StudyLog::getCardId() const {
    return card.getId();
}

const DateTime& StudyLog::getDate() const {
    return date;
}

const string& StudyLog::getRating() const {
    return rating;
}

int StudyLog::getResponseTime() const {
    return responseTime;
}
