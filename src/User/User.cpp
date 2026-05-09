#include "User/User.h"
#include <ctime>
#include <iomanip>
#include <iostream>
#include <set>

using namespace std;

namespace {

bool sameCalendarDay(const DateTime& a, const DateTime& b) {
    tm aTm = a.getLocalTm();
    tm bTm = b.getLocalTm();
    return aTm.tm_year == bTm.tm_year && aTm.tm_mon == bTm.tm_mon && aTm.tm_mday == bTm.tm_mday;
}

int calendarDayKey(const DateTime& dt) {
    tm t = dt.getLocalTm();
    return (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday;
}

int previousCalendarDayKey(int ymd) {
    int y = ymd / 10000;
    int mo = (ymd / 100) % 100;
    int d = ymd % 100;
    tm t{};
    t.tm_year = y - 1900;
    t.tm_mon = mo - 1;
    t.tm_mday = d;
    t.tm_hour = 12;
    t.tm_min = 0;
    t.tm_sec = 0;
    t.tm_isdst = -1;
    time_t tt = mktime(&t);
    if (tt == static_cast<time_t>(-1))
        return ymd;
    DateTime pivot(tt);
    pivot.addDays(-1);
    return calendarDayKey(pivot);
}

} // namespace
string User::ratingLabelForQuality(int quality) const {
    const char* names[] = {"Again", "Hard", "Good", "Easy"};
    if (quality >= 0 && quality < 4)
        return names[quality];
    return "Unknown";
}

double User::retentionRatePercent(const vector<StudyLog>& logs) const {
    int total = 0;
    int recalled = 0;
    for (const StudyLog& L : logs) {
        if (L.getUserId() != id)
            continue;
        total++;
        if (L.getRating() != "Again")
            recalled++;
    }
    if (total == 0)
        return 0.0;
    return 100.0 * static_cast<double>(recalled) / static_cast<double>(total);
}

string User::formatDailyProgressSummary(const vector<StudyLog>& logs, const DateTime& day) const {
    int reviews = 0;
    for (const StudyLog& L : logs) {
        if (L.getUserId() != id)
            continue;
        if (sameCalendarDay(L.getDate(), day))
            reviews++;
    }
    tm dayTm = day.getLocalTm();
    char dateBuf[16];
    strftime(dateBuf, sizeof(dateBuf), "%d/%m/%Y", &dayTm);
    return string("On ") + dateBuf + ", you reviewed " + to_string(reviews) + " time(s)";
}

User::User()
    : id(),
      name(""),
      email(""),
      password(""),
      target(""),
      estimatedLevel("Beginner"),
      streak(0),
      flashCardLists() {}

User::User(const Uuid& userId, const string& name, const string& email, const string& password,
           const string& target, int streak)
    : id(userId),
      name(name),
      email(email),
      password(password),
      target(target),
      estimatedLevel("Beginner"),
      streak(streak),
      flashCardLists() {}

const Uuid& User::getId() const { return id; }
void User::setId(const Uuid& value) { id = value; }

const string& User::getName() const { return name; }
void User::setName(const string& value) { name = value; }

const string& User::getEmail() const { return email; }
void User::setEmail(const string& value) { email = value; }

const string& User::getPassword() const { return password; }
void User::setPassword(const string& value) { password = value; }

const string& User::getTarget() const { return target; }
void User::setTarget(const string& value) { target = value; }

const string& User::getEstimatedLevel() const { return estimatedLevel; }
void User::setEstimatedLevel(const string& value) { estimatedLevel = value; }

void User::recalculateEstimatedLevel(const vector<StudyLog>& logs) {
    set<Uuid> distinctCards;
    int totalReviews = 0;
    int goodOrEasy = 0;
    for (const StudyLog& L : logs) {
        if (L.getUserId() != id)
            continue;
        distinctCards.insert(L.getCardId());
        totalReviews++;
        const string& r = L.getRating();
        if (r == "Good" || r == "Easy")
            goodOrEasy++;
    }

    const double accuracy =
        totalReviews > 0 ? 100.0 * static_cast<double>(goodOrEasy) / static_cast<double>(totalReviews) : 0.0;
    const double retention = retentionRatePercent(logs);
    const size_t nCards = distinctCards.size();

    const string before = estimatedLevel;
    string tier = "Beginner";
    if (totalReviews < 8) {
        tier = "Beginner";
    } else if (accuracy >= 66.0 && retention >= 58.0 && nCards >= 38 && totalReviews >= 85) {
        tier = "Advanced";
    } else if (accuracy >= 48.0 && retention >= 46.0 && nCards >= 12 && totalReviews >= 22) {
        tier = "Intermediate";
    } else {
        tier = "Beginner";
    }
    estimatedLevel = tier;
    if (before != estimatedLevel)
        cout << "\nEstimated proficiency: " << estimatedLevel << " (was " << before << ").\n";
}

int User::getStreak() const { return streak; }
void User::setStreak(int value) { streak = value; }

vector<FlashCardList>& User::getFlashCardLists() { return flashCardLists; }

const vector<FlashCardList>& User::getFlashCardLists() const { return flashCardLists; }

FlashCardList* User::findFlashCardList(const Uuid& listId) {
    for (FlashCardList& L : flashCardLists) {
        if (L.getId() == listId)
            return &L;
    }
    return nullptr;
}

void User::viewProgress(const vector<StudyLog>& logs) const {
    cout << "---- Progress: " << name << " ----\n";
    cout << "Target: " << target << " | Level: " << estimatedLevel << " | Streak: " << streak << " day(s)\n";
    cout << "Flash card lists: " << flashCardLists.size() << "\n";
    cout << "Retention (non-Again / all reviews): " << retentionRatePercent(logs) << "%\n";
    cout << formatDailyProgressSummary(logs, DateTime::now()) << "\n";
}

void User::showDashboard(const vector<StudyLog>& logs) const {
    set<Uuid> distinctCards;
    set<int> studyDays;
    int totalReviews = 0;
    int goodOrEasy = 0;
    for (const StudyLog& L : logs) {
        if (L.getUserId() != id)
            continue;
        distinctCards.insert(L.getCardId());
        studyDays.insert(calendarDayKey(L.getDate()));
        totalReviews++;
        const string& r = L.getRating();
        if (r == "Good" || r == "Easy")
            goodOrEasy++;
    }

    const int todayK = calendarDayKey(DateTime::now());
    DateTime y = DateTime::now();
    y.addDays(-1);
    const int yestK = calendarDayKey(y);

    int streakDays = 0;
    int anchor = 0;
    if (studyDays.count(todayK))
        anchor = todayK;
    else if (studyDays.count(yestK))
        anchor = yestK;
    if (anchor != 0) {
        int cur = anchor;
        while (studyDays.count(cur)) {
            streakDays++;
            cur = previousCalendarDayKey(cur);
        }
    }

    double accuracy = 0.0;
    if (totalReviews > 0)
        accuracy = 100.0 * static_cast<double>(goodOrEasy) / static_cast<double>(totalReviews);

    cout << "\n------ Dashboard ------\n\n";
    cout << "- Level: " << estimatedLevel << " (Beginner / Intermediate / Advanced)\n";
    cout << "- Words studied: " << distinctCards.size() << " (distinct cards with at least one review)\n";
    cout << "- Study streak: " << streakDays
         << " day(s) (from logs; counts if you studied today or yesterday)\n";
    cout << "- Accuracy: " << fixed << setprecision(1) << accuracy
         << "% (Good + Easy / all review sessions)\n";
}

void User::study(FlashCardList& flashCardList, vector<StudyLog>& studyLogs, bool announceIfNoDue) {
    FlashCardList* mine = findFlashCardList(flashCardList.getId());
    if (!mine || mine != &flashCardList) {
        cout << "This flash card list does not belong to the user.\n";
        return;
    }

    bool any = false;
    for (Flashcard& card : flashCardList.getCards()) {
        // if (!card.isDue())
        //     continue;
        any = true;
        cout << "\n--- Review card (" << uuidToString(card.getId()) << ") ---\n";
        card.getWord().displayFlashCardFlip();
        cout << "\nRate (0 Again, 1 Hard, 2 Good, 3 Easy): ";
        int q = 2;
        if (!(cin >> q) || q < 0 || q > 3) {
            cin.clear();
            cin.ignore(10000, '\n');
            q = 2;
        } else {
            cin.ignore(10000, '\n');
        }

        studyLogs.push_back(StudyLog(makeUuid(), *this, card, DateTime::now(), ratingLabelForQuality(q), 0));
    }
    if (any)
        recalculateEstimatedLevel(studyLogs);
    if (!any && announceIfNoDue)
        cout << "No due cards in this list.\n";
}
