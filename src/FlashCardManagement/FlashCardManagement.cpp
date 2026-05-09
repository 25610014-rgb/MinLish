#include "FlashCardManagement/FlashCardManagement.h"
#include "App/App.h"
#include "Uuid/Uuid.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using namespace std;

namespace {

string trimAscii(const string& in) {
    size_t a = 0;
    while (a < in.size() && isspace(static_cast<unsigned char>(in[a])))
        ++a;
    size_t b = in.size();
    while (b > a && isspace(static_cast<unsigned char>(in[b - 1])))
        --b;
    return in.substr(a, b - a);
}

vector<string> relatedWordsFromLine(const string& line) {
    vector<string> out;
    string cur;
    for (char c : line) {
        if (c == ',' || c == ';') {
            string t = trimAscii(cur);
            if (!t.empty())
                out.push_back(t);
            cur.clear();
        } else
            cur += c;
    }
    string t = trimAscii(cur);
    if (!t.empty())
        out.push_back(t);
    return out;
}

void printListsForCardPick(vector<FlashCardList>& lists) {
    for (size_t i = 0; i < lists.size(); ++i) {
        const FlashCardList& L = lists[i];
        cout << (i + 1) << ". " << L.getName() << " | " << L.getCards().size() << " card(s)\n";
        if (!L.getTags().empty()) {
            cout << "   Tags: ";
            for (size_t t = 0; t < L.getTags().size(); ++t) {
                if (t)
                    cout << ", ";
                cout << L.getTags()[t];
            }
            cout << "\n";
        }
    }
}

bool readListChoice(size_t nLists, int& outChoice) {
    cout << "Choose list (1-" << nLists << "): ";
    if (!(cin >> outChoice)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input.\n";
        return false;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    if (outChoice < 1 || outChoice > static_cast<int>(nLists)) {
        cout << "Invalid choice.\n";
        return false;
    }
    return true;
}

string joinRelated(const vector<string>& v) {
    string s;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i)
            s += ", ";
        s += v[i];
    }
    return s;
}

void promptWordField(const string& label, const string& current, string& field, bool trimLine) {
    cout << label << " [" << current << "] (Enter to keep): ";
    string line;
    getline(cin, line);
    if (trimLine)
        line = trimAscii(line);
    else {
        size_t a = 0;
        while (a < line.size() && isspace(static_cast<unsigned char>(line[a])))
            ++a;
        size_t b = line.size();
        while (b > a && isspace(static_cast<unsigned char>(line[b - 1])))
            --b;
        line = line.substr(a, b - a);
    }
    if (!line.empty())
        field = line;
}

} // namespace

FlashCardManagement::FlashCardManagement(App& app) : app_(app) {}

void FlashCardManagement::menuFlashcardManagement() {
    int sub = -1;
    while (sub != 0) {
        cout << "\n===== Flashcard management =====\n";
        cout << "Each card is an item that wraps word data (front/back, etc.).\n";
        cout << "1. Add card (word) to a list\n";
        cout << "2. Study a list\n";
        cout << "3. Update a card\n";
        cout << "4. Delete a card from a list\n";
        cout << "0. Back\n";
        cout << "Choice: ";
        if (!(cin >> sub)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (sub == 0)
            break;
        if (sub == 1)
            menuAddSampleCard();
        else if (sub == 2)
            menuStudyList();
        else if (sub == 3)
            menuUpdateCard();
        else if (sub == 4)
            menuDeleteCard();
        else
            cout << "Unknown option.\n";
    }
}

void FlashCardManagement::menuAddSampleCard() {
    User* me = app_.requireCurrentUser();
    if (!me)
        return;
    app_.cleanConsoleBeforeMenu();
    vector<FlashCardList>& lists = me->getFlashCardLists();
    if (lists.empty()) {
        cout << "No flash card lists yet. Create one first.\n";
        return;
    }
    for (size_t i = 0; i < lists.size(); ++i) {
        const FlashCardList& L = lists[i];
        cout << (i + 1) << ". " << L.getName() << " | " << L.getCards().size() << " card(s)\n";
        if (!L.getTags().empty()) {
            cout << "   Tags: ";
            for (size_t t = 0; t < L.getTags().size(); ++t) {
                if (t)
                    cout << ", ";
                cout << L.getTags()[t];
            }
            cout << "\n";
        }
    }
    cout << "Choose list (1-" << lists.size() << "): ";
    int choice = 0;
    if (!(cin >> choice)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input.\n";
        return;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    if (choice < 1 || choice > static_cast<int>(lists.size())) {
        cout << "Invalid choice.\n";
        return;
    }
    FlashCardList& L = lists[static_cast<size_t>(choice - 1)];
    cout << "\n--- New word (empty = skip for optional fields) ---\n";
    string wordText, pronunciation, description, meaning, example, collocation, relatedLine, note;
    cout << "Word text (required): ";
    getline(cin, wordText);
    wordText = trimAscii(wordText);
    if (wordText.empty()) {
        cout << "Word text cannot be empty.\n";
        return;
    }
    cout << "Pronunciation: ";
    getline(cin, pronunciation);
    cout << "Meaning: ";
    getline(cin, meaning);
    cout << "Description: ";
    getline(cin, description);
    cout << "Example: ";
    getline(cin, example);
    cout << "Collocation: ";
    getline(cin, collocation);
    cout << "Related words (comma or semicolon separated): ";
    getline(cin, relatedLine);
    cout << "Note: ";
    getline(cin, note);
    Word w(makeUuid(), wordText, pronunciation, description, meaning, example, collocation,
           relatedWordsFromLine(relatedLine), note);
    const Flashcard newCard(makeUuid(), w);
    L.getCards().push_back(newCard);
    FileManager::saveUserFlashCardListsBundle(me->getId(), lists);
    cout << "Card added (auto id " << uuidToString(newCard.getId()) << ").\n";
}

void FlashCardManagement::menuUpdateCard() {
    User* me = app_.requireCurrentUser();
    if (!me)
        return;
    app_.cleanConsoleBeforeMenu();
    vector<FlashCardList>& lists = me->getFlashCardLists();
    if (lists.empty()) {
        cout << "No flash card lists yet. Create one first.\n";
        return;
    }
    printListsForCardPick(lists);
    int choice = 0;
    if (!readListChoice(lists.size(), choice))
        return;
    FlashCardList& L = lists[static_cast<size_t>(choice - 1)];
    if (L.getCards().empty()) {
        cout << "This list has no cards.\n";
        return;
    }
    for (size_t i = 0; i < L.getCards().size(); ++i) {
        const Flashcard& c = L.getCards()[i];
        cout << (i + 1) << ". \"" << c.getWord().getWordText() << "\" | id " << uuidToString(c.getId())
             << " | due=" << (c.isDue() ? "yes" : "no") << "\n";
    }
    cout << "Choose card (1-" << L.getCards().size() << "): ";
    int cj = 0;
    if (!(cin >> cj)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input.\n";
        return;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    if (cj < 1 || cj > static_cast<int>(L.getCards().size())) {
        cout << "Invalid choice.\n";
        return;
    }
    Flashcard& card = L.getCards()[static_cast<size_t>(cj - 1)];
    Word& w = card.getWord();
    cout << "\n--- Edit word (SRS ease/interval left unchanged) ---\n";
    {
        string wt = w.getWordText();
        promptWordField("Word text", wt, wt, true);
        if (wt.empty()) {
            cout << "Word text cannot be empty.\n";
            return;
        }
        w.setWordText(wt);
    }

    string pr = w.getPronunciation();
    promptWordField("Pronunciation", pr, pr, true);
    w.setPronunciation(pr);
    string mn = w.getMeaning();
    promptWordField("Meaning", mn, mn, true);
    w.setMeaning(mn);
    string desc = w.getDescription();
    promptWordField("Description", desc, desc, true);
    w.setDescription(desc);
    string ex = w.getExample();
    promptWordField("Example", ex, ex, true);
    w.setExample(ex);
    string col = w.getCollocation();
    promptWordField("Collocation", col, col, true);
    w.setCollocation(col);
    string relLine = joinRelated(w.getRelatedWords());
    cout << "Related words [" << relLine << "] (Enter to keep; or comma/semicolon separated): ";
    string relIn;
    getline(cin, relIn);
    relIn = trimAscii(relIn);
    if (!relIn.empty())
        w.setRelatedWords(relatedWordsFromLine(relIn));
    string nt = w.getNote();
    promptWordField("Note", nt, nt, true);
    w.setNote(nt);

    FileManager::saveUserFlashCardListsBundle(me->getId(), lists);
    cout << "Card updated (id " << uuidToString(card.getId()) << ").\n";
}

void FlashCardManagement::menuDeleteCard() {
    User* me = app_.requireCurrentUser();
    if (!me)
        return;
    app_.cleanConsoleBeforeMenu();
    vector<FlashCardList>& lists = me->getFlashCardLists();
    if (lists.empty()) {
        cout << "No flash card lists yet. Create one first.\n";
        return;
    }
    printListsForCardPick(lists);
    int choice = 0;
    if (!readListChoice(lists.size(), choice))
        return;
    FlashCardList& L = lists[static_cast<size_t>(choice - 1)];
    if (L.getCards().empty()) {
        cout << "This list has no cards.\n";
        return;
    }
    for (size_t i = 0; i < L.getCards().size(); ++i) {
        const Flashcard& c = L.getCards()[i];
        cout << (i + 1) << ". \"" << c.getWord().getWordText() << "\" | id " << uuidToString(c.getId()) << "\n";
    }
    cout << "Choose card (1-" << L.getCards().size() << "): ";
    int cj = 0;
    if (!(cin >> cj)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input.\n";
        return;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    if (cj < 1 || cj > static_cast<int>(L.getCards().size())) {
        cout << "Invalid choice.\n";
        return;
    }
    const Uuid cid = L.getCards()[static_cast<size_t>(cj - 1)].getId();
    cout << "Delete this card permanently?" << endl << "Type y to confirm (y/n): ";
    string confirm;
    getline(cin, confirm);
    if (confirm.size() != 1 || (confirm[0] != 'y' && confirm[0] != 'Y')) {
        cout << "Cancelled.\n";
        return;
    }
    L.removeCard(cid);
    FileManager::saveUserFlashCardListsBundle(me->getId(), lists);
    cout << "Card removed.\n";
}

void FlashCardManagement::menuStudyList() {
    User* me = app_.requireCurrentUser();
    if (!me)
        return;
    app_.cleanConsoleBeforeMenu();
    vector<FlashCardList>& lists = me->getFlashCardLists();
    if (lists.empty()) {
        cout << "No flash card lists yet. Create one first.\n";
        return;
    }
    for (size_t i = 0; i < lists.size(); ++i) {
        const FlashCardList& L = lists[i];
        cout << (i + 1) << ". " << L.getName() << " | " << L.getCards().size() << " card(s), " << L.countDueCards()
             << " due\n";
        if (!L.getTags().empty()) {
            cout << "   Tags: ";
            for (size_t t = 0; t < L.getTags().size(); ++t) {
                if (t)
                    cout << ", ";
                cout << L.getTags()[t];
            }
            cout << "\n";
        }
    }
    cout << "Choose list (1-" << lists.size() << "): ";
    int listChoice = 0;
    if (!(cin >> listChoice)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input.\n";
        return;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    if (listChoice < 1 || listChoice > static_cast<int>(lists.size())) {
        cout << "Invalid choice.\n";
        return;
    }
    me->study(lists[static_cast<size_t>(listChoice - 1)], app_.studyLogs);
    FileManager::saveUserFlashCardListsBundle(me->getId(), lists);
    vector<StudyLog> logsForUser;
    for (const StudyLog& L : app_.studyLogs) {
        if (L.getUserId() == me->getId())
            logsForUser.push_back(L);
    }
    if (!FileManager::saveStudyLogs(me->getId(), logsForUser))
        cout << "Warning: could not save study logs to disk.\n";
    else
        cout << "Study session saved to " << FileManager::studyLogJsonPath(me->getId()) << ".\n";
    FileManager::saveUsers(app_.users);
}
