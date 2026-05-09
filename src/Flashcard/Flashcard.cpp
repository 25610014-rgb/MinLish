#include "Flashcard/Flashcard.h"
#include <algorithm>
#include <cmath>

using namespace std;

Flashcard::Flashcard()
    : id(),
      easeFactor(DEFAULT_EASE_FACTOR),
      interval(1),
      repetitions(0),
      nextReviewDate(DateTime::now()),
      word() {}

Flashcard::Flashcard(const Uuid& cardId, const Word& w)
    : id(cardId),
      easeFactor(DEFAULT_EASE_FACTOR),
      interval(1),
      repetitions(0),
      nextReviewDate(DateTime::now()),
      word(w) {}

const Uuid& Flashcard::getId() const { return id; }
void Flashcard::setId(const Uuid& value) { id = value; }

double Flashcard::getEaseFactor() const { return easeFactor; }
void Flashcard::setEaseFactor(double value) {
    easeFactor = max(MIN_EASE_FACTOR, value);
}

int Flashcard::getInterval() const { return interval; }
void Flashcard::setInterval(int value) {
    interval = max(1, value);
}

int Flashcard::getRepetitions() const { return repetitions; }
void Flashcard::setRepetitions(int value) {
    repetitions = max(0, value);
}

const DateTime& Flashcard::getNextReviewDate() const { return nextReviewDate; }
void Flashcard::setNextReviewDate(const DateTime& value) { nextReviewDate = value; }

const Word& Flashcard::getWord() const { return word; }
Word& Flashcard::getWord() { return word; }
void Flashcard::setWord(const Word& value) { word = value; }



void Flashcard::scheduleNextReviewFromNow() {
    nextReviewDate = DateTime::now();
    nextReviewDate.addDays(max(1, interval));
}

bool Flashcard::isDue() const {
    // due nếu nextReviewDate <= now
    return nextReviewDate <= DateTime::now();
}


void Flashcard::updateStats(int quality) {
    // Chuẩn hóa input 
    quality = std::clamp(quality, 0, 3);

    // Map sang SM-2 (0–5 scale)
    int sm2Quality = 4; // Good mặc định
    if (quality == 0) sm2Quality = 2;   // Again
    else if (quality == 1) sm2Quality = 3; // Hard
    else if (quality == 3) sm2Quality = 5; // Easy

    // Nếu quên → reset 
    if (quality == 0) {
        repetitions = 0;
        interval = 1;

        // giảm mạnh easeFactor 
        easeFactor = max(MIN_EASE_FACTOR, easeFactor - 0.2);

        scheduleNextReviewFromNow();
        return;
    }

    // Nếu nhớ → tăng repetitions
    repetitions++;

    //  Tính interval 
    if (repetitions == 1) {
        interval = 1;
    } else if (repetitions == 2) {
        if (quality == 1) interval = 3;   // Hard
        else interval = 6;               // Good/Easy
    } else {
        double multiplier = easeFactor;

     
        if (quality == 1) multiplier *= 0.85;   // Hard → học sớm hơn
        if (quality == 3) multiplier *= 1.15;   // Easy → giãn ra

        interval = max(1, (int)std::lround(interval * multiplier));
    }

    //  Update easeFactor (SM-2 chuẩn )
    easeFactor = easeFactor + 
        (0.1 - (5 - sm2Quality) * (0.08 + (5 - sm2Quality) * 0.02));

    if (easeFactor < MIN_EASE_FACTOR)
        easeFactor = MIN_EASE_FACTOR;

    // Lên lịch học lại
    scheduleNextReviewFromNow();
}