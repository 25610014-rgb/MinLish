#ifndef FLASHCARDLIST_H
#define FLASHCARDLIST_H

#include "Flashcard/Flashcard.h"
#include "Uuid/Uuid.h"
#include <string>
#include <vector>

using namespace std;

class FlashCardList
{
private:
    Uuid id;
    string name;
    string description;
    vector<string> tags;
    vector<Flashcard> cards;

public:
    FlashCardList();
    FlashCardList(const Uuid& listId, const string& name, const string& description = string{});

    const Uuid& getId() const;
    void setId(const Uuid& value);
    const string& getName() const;
    void setName(const string& value);
    const string& getDescription() const;
    void setDescription(const string& value);
    const vector<string>& getTags() const;
    vector<string>& getTags();

    vector<Flashcard> &getCards();
    const vector<Flashcard> &getCards() const;

    void addCard(const Flashcard &card);
    void removeCard(const Uuid &cardId);
    void viewProcess() const;
    int countDueCards() const;
};

#endif