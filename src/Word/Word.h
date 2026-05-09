#ifndef WORD_H
#define WORD_H

#include "Uuid/Uuid.h"
#include <string>
#include <vector>

using namespace std;

class Word {
private:
    Uuid id;
    string wordText;
    string pronunciation;
    string description;
    string meaning;
    string example;
    string collocation;
    vector<string> relatedWords;
    string note;

public:
    Word();
    Word(const Uuid& wordId, const string& wordText, const string& pronunciation,
         const string& description, const string& meaning,
         const string& example, const string& collocation, const vector<string>& relatedWords, const string& note);
    Word(const string wordText, const string pronunciation,
         const string description, const string meaning,
         const string example, const string collocation, const vector<string>& relatedWords, const string note);

    const Uuid& getId() const;
    void setId(const Uuid& value);
    const string& getWordText() const;
    const string& getPronunciation() const;
    const string& getDescription() const;
    const string& getMeaning() const;
    const string& getExample() const;
    const string& getCollocation() const;
    const vector<string>& getRelatedWords() const;
    const string& getNote() const;

    void setWordText(const string& wordText);
    void setPronunciation(const string& pronunciation);
    void setDescription(const string& description);
    void setMeaning(const string& meaning);
    void setExample(const string& example);
    void setCollocation(const string& collocation);
    void setRelatedWords(const vector<string>& relatedWords);
    void setNote(const string& note);

    void displayWord() const;
    void displayFlashCardFlip() const;
};
#endif
