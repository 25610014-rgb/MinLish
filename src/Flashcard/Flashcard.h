#ifndef FLASHCARD_H
#define FLASHCARD_H

#include "DateTime/DateTime.h"
#include "Uuid/Uuid.h"
#include "Word/Word.h"

using namespace std;

class Flashcard
{
private:
    Uuid id;
    double easeFactor;
    int interval;
    int repetitions;
    DateTime nextReviewDate;
    Word word;

    static constexpr double MIN_EASE_FACTOR = 1.3;
    static constexpr double DEFAULT_EASE_FACTOR = 2.5;

    void scheduleNextReviewFromNow();

public:
    Flashcard();
    Flashcard(const Uuid &cardId, const Word &word);

    const Uuid &getId() const;
    void setId(const Uuid &value);
    double getEaseFactor() const;
    void setEaseFactor(double value);
    int getInterval() const;
    void setInterval(int value);
    int getRepetitions() const;
    void setRepetitions(int value);
    const DateTime &getNextReviewDate() const;
    void setNextReviewDate(const DateTime &value);
    const Word &getWord() const;
    Word &getWord();
    void setWord(const Word &value);

    bool isDue() const;
    void updateStats(int quality);
};

#endif
