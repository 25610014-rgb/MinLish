#include "Word/Word.h"
#include "Uuid/Uuid.h"
#include <chrono>
#include <iostream>
#include <string>
#include <thread>

using namespace std;
// ===== Constructor mặc định =====
Word::Word() {
    id = Uuid();
    wordText = "";
    pronunciation = "";
    description = "";
    meaning = "";
    example = "";
    collocation = "";
    relatedWords = {};
    note = "";
}

// ===== Constructor có tham số (legacy: id = nil) =====
Word::Word(const string wordText, const string pronunciation,
           const string description, const string meaning,
           const string example, const string collocation,
           const vector<string>& relatedWords, const string note)
    : Word(Uuid(), wordText, pronunciation, description, meaning, example, collocation, relatedWords, note) {}

Word::Word(const Uuid& wordId, const string& wordText, const string& pronunciation,
           const string& description, const string& meaning,
           const string& example, const string& collocation,
           const vector<string>& relatedWords, const string& note)
    : id(wordId),
      wordText(wordText),
      pronunciation(pronunciation),
      description(description),
      meaning(meaning),
      example(example),
      collocation(collocation),
      relatedWords(relatedWords),
      note(note) {}

// ===== Getter =====
const Uuid& Word::getId() const { return id; }

void Word::setId(const Uuid& value) { id = value; }

const string& Word::getWordText() const {
    return wordText;
}

const string& Word::getPronunciation() const {
    return pronunciation;
}

const string& Word::getDescription() const {
    return description;
}

const string& Word::getMeaning() const {
    return meaning;
}

const string& Word::getExample() const {
    return example;
}

const string& Word::getCollocation() const {
    return collocation;
}

const vector<string>& Word::getRelatedWords() const {
    return relatedWords;
}

const string& Word::getNote() const {
    return note;
}

// ===== Setter (tự thêm theo yêu cầu đề) =====
void Word::setWordText(const string& wordText) {
    this->wordText = wordText;
}

void Word::setPronunciation(const string& pronunciation) {
    this->pronunciation = pronunciation;
}

void Word::setDescription(const string& description) {
    this->description = description;
}

void Word::setMeaning(const string& meaning) {
    this->meaning = meaning;
}

void Word::setExample(const string& example) {
    this->example = example;
}

void Word::setCollocation(const string& collocation) {
    this->collocation = collocation;
}

void Word::setRelatedWords(const vector<string>& relatedWords) {
    this->relatedWords = relatedWords;
}

void Word::setNote(const string& note) {
    this->note = note;
}

// ===== displayWord =====
void Word::displayWord() const {
    if (!id.is_nil())
        cout << "Word id: " << uuidToString(id) << endl;
    cout << "Word: " << wordText << endl;
    cout << "Pronunciation: " << pronunciation << endl;
    cout << "Description: " << description << endl;
    cout << "Meaning: " << meaning << endl;
    cout << "Example: " << example << endl;
    cout << "Collocation: " << collocation << endl;

    cout << "Related Words: ";
    for (const auto& w : relatedWords) {
        cout << w << ", ";
    }
    cout << endl;

    cout << "Note: " << note << endl;
}

namespace {
constexpr int kFlashCardInnerWidth = 44;

void printFlashCardTop(const char* title) {
    const string t(title);
    int pad = kFlashCardInnerWidth - static_cast<int>(t.size());
    if (pad < 0)
        pad = 0;
    cout << '\n';
    cout << '+' << string(kFlashCardInnerWidth + 2, '-') << "+\n";
    cout << "| " << t << string(static_cast<size_t>(pad), ' ') << " |\n";
    cout << '+' << string(kFlashCardInnerWidth + 2, '-') << "+\n";
}

void runFlipAnimation() {
    static const char* frames[] = {"|", "/", "-", "\\"};
    const int cycles = 3;
    const int frameMs = 90;
    for (int i = 0; i < cycles * 4; ++i) {
        cout << '\r' << "  " << frames[i % 4] << "  flipping..." << flush;
        this_thread::sleep_for(chrono::milliseconds(frameMs));
    }
    cout << '\r' << string(40, ' ') << '\r';
}
}  // namespace

void Word::displayFlashCardFlip() const {
    printFlashCardTop("FRONT (word)");
    cout << '\n';
    if (wordText.empty())
        cout << "  (no word)\n";
    else
        cout << "  " << wordText << '\n';

    cout << '\n';
    runFlipAnimation();

    printFlashCardTop("BACK (meaning + example)");
    cout << '\n';
    cout << "  Meaning: " << (meaning.empty() ? "(none)" : meaning) << '\n';
    cout << "  Example: " << (example.empty() ? "(none)" : example) << '\n';
    cout << '\n';
}
