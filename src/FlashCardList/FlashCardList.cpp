#include "FlashCardList.h"
#include "Uuid/Uuid.h"
#include <algorithm>
#include <iostream>
#include <iomanip>
using namespace std;

FlashCardList::FlashCardList() : id(), name(), description(), tags(), cards() {}

FlashCardList::FlashCardList(const Uuid& listId, const string& listName, const string& desc)
    : id(listId), name(listName), description(desc), tags(), cards() {}

const Uuid& FlashCardList::getId() const { return id; }

void FlashCardList::setId(const Uuid& value) { id = value; }

const string& FlashCardList::getName() const { return name; }

void FlashCardList::setName(const string& newName) { name = newName; }

const string& FlashCardList::getDescription() const { return description; }

void FlashCardList::setDescription(const string& value) { description = value; }

const vector<string>& FlashCardList::getTags() const { return tags; }

vector<string>& FlashCardList::getTags() { return tags; }
vector<Flashcard> &FlashCardList::getCards()
{
    return cards;
}
const vector<Flashcard> &FlashCardList::getCards() const
{
    return cards;
}

// addCard
void FlashCardList::addCard(const Flashcard &card)
{
    for (const auto &c : cards)
    {
        if (c.getId() == card.getId())
        {
            cout << "[addCard] Card with ID " << uuidToString(card.getId()) << " already exists in the list." << endl;
            return;
        }
    }
    cards.push_back(card);
    cout << "[addCard] Card added successfully." << endl;
}

void FlashCardList::removeCard(const Uuid& cardId) {
    const auto oldSize = cards.size();
    cards.erase(remove_if(cards.begin(), cards.end(),
                          [&cardId](const Flashcard& c) { return c.getId() == cardId; }),
                cards.end());
    if (cards.size() == oldSize)
        cout << "[removeCard] Card with ID " << uuidToString(cardId) << " not found in the list.\n";
}

int FlashCardList::countDueCards() const {
    int n = 0;
    for (const Flashcard& c : cards) {
        if (c.isDue())
            ++n;
    }
    return n;
}

// viewProcess
void FlashCardList::viewProcess() const
{
    int totalCards = (int)cards.size();
    int dueCards = countDueCards();
    int reviewedCards = totalCards - dueCards;
    int totalreps = 0;
    double totalEF = 0.0;
    for (const auto &card : cards)
    {
        totalreps += card.getRepetitions();
        totalEF += card.getEaseFactor();
    }
    double avgEF = totalCards > 0 ? totalEF / totalCards : 0.0;
    cout << "Flash card list: " << name << endl;
    cout << "Total Cards: " << totalCards << endl;
    cout << "Due Today: " << dueCards << endl;
    cout << "Reviewed : " << reviewedCards << endl;
    cout << "Total Repetitions: " << totalreps << endl;
    cout << "Average Ease Factor: " << fixed << setprecision(2) << avgEF << endl;
    if (totalCards > 0)
    {
        int barWidth = 30;
        int filled = (int)((double)reviewedCards / totalCards * barWidth);
        cout << "Progress: [";
        for (int i = 0; i < barWidth; ++i)
        {
            cout << (i < filled ? "#" : " ");
        }
        cout << "]" << reviewedCards << "/" << totalCards << " cards reviewed." << endl;
    }
}