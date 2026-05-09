#include "FlashCardListManagement/FlashCardListManagement.h"
#include "App/App.h"
#include "Uuid/Uuid.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>
#include <set>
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
    if (!(static_cast<bool>(cin >> outChoice))) {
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

FlashCardListManagement::FlashCardListManagement(App& app) : app_(app) {}

void FlashCardListManagement::menuFlashcardListManagement() {
    int sub = -1;
    while (sub != 0) {

        cout << "\n===== Flashcard list management =====\n";
        cout << "A list is a deck; cards (with words) live inside a list.\n";
        cout << "1. Create flash card list\n";
        cout << "2. List all my flash card lists\n";
        cout << "3. Update a flash card list (name, description)\n";
        cout << "4. Delete a flash card list (all cards in it; study logs for those cards removed)\n";
        cout << "0. Back\n";
        cout << "Choice: ";
        if (!(static_cast<bool>(cin >> sub))) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (sub == 0)
            break;
        if (sub == 1)
            menuCreateFlashCardList();
        else if (sub == 2)
            menuListFlashCardLists();
        else if (sub == 3)
            menuUpdateFlashCardList();
        else if (sub == 4)
            menuDeleteFlashCardList();
        else
            cout << "Unknown option.\n";
    }
}

void FlashCardListManagement::menuCreateFlashCardList() {
    app_.cleanConsoleBeforeMenu();
    User* me = app_.requireCurrentUser();
    if (!me)
        return;
    auto trimCopy = [](const string& in) {
        string s = in;
        while (!s.empty() && (s.back() == ' ' || s.back() == '\t'))
            s.pop_back();
        const size_t st = s.find_first_not_of(" \t");
        if (st == string::npos)
            return string{};
        return s.substr(st);
    };

    string name;
    for (;;) {
        cout << "Flash card list name: ";
        getline(cin, name);
        name = trimCopy(name);
        if (name.empty()) {
            cout << "Name cannot be empty.\n";
            continue;
        }
        bool duplicate = false;
        for (const FlashCardList& L : me->getFlashCardLists()) {
            if (trimCopy(L.getName()) == name) {
                duplicate = true;
                break;
            }
        }
        if (duplicate) {
            cout << "A flash card list with that name already exists. Try another name.\n";
            continue;
        }
        break;
    }
    string desc;
    cout << "Description (optional, Enter to skip): ";
    getline(cin, desc);
    desc = trimCopy(desc);
    string tagLine;
    cout << "Tags (optional, comma-separated, e.g. IELTS, Business): ";
    getline(cin, tagLine);

    const Uuid lid = makeUuid();
    me->getFlashCardLists().push_back(FlashCardList(lid, name, desc));
    me->getFlashCardLists().back().getTags() = relatedWordsFromLine(tagLine);
    FileManager::saveUserFlashCardListsBundle(me->getId(), me->getFlashCardLists());
    cout << "Flash card list created (auto id " << uuidToString(lid) << ").\n";
}

void FlashCardListManagement::menuUpdateFlashCardList() {
    User* me = app_.requireCurrentUser();
    if (!me)
        return;
    app_.cleanConsoleBeforeMenu();
    vector<FlashCardList>& lists = me->getFlashCardLists();
    if (lists.empty()) {
        cout << "No flash card lists yet.\n";
        return;
    }
    printListsForCardPick(lists);
    int choice = 0;
    if (!readListChoice(lists.size(), choice))
        return;
    FlashCardList& L = lists[static_cast<size_t>(choice - 1)];
    cout << "\n--- Update list (id " << uuidToString(L.getId()) << ") ---\n";
    string nm = L.getName();
    promptWordField("List name", nm, nm, true);
    if (nm.empty()) {
        cout << "Name cannot be empty.\n";
        return;
    }
    for (size_t i = 0; i < lists.size(); ++i) {
        if (&lists[i] == &L)
            continue;
        if (trimAscii(lists[i].getName()) == trimAscii(nm)) {
            cout << "Another list already uses that name.\n";
            return;
        }
    }
    L.setName(nm);

    string desc = L.getDescription();
    cout << "Description [" << desc << "] (Enter to keep; . to clear): ";
    string dline;
    getline(cin, dline);
    {
        const string t = trimAscii(dline);
        if (t == ".")
            L.setDescription("");
        else if (!t.empty())
            L.setDescription(t);
    }

    FileManager::saveUserFlashCardListsBundle(me->getId(), lists);
    cout << "List updated.\n";
}

void FlashCardListManagement::menuDeleteFlashCardList() {
    User* me = app_.requireCurrentUser();
    if (!me)
        return;
    app_.cleanConsoleBeforeMenu();
    vector<FlashCardList>& lists = me->getFlashCardLists();
    if (lists.empty()) {
        cout << "No flash card lists yet.\n";
        return;
    }
    printListsForCardPick(lists);
    int choice = 0;
    if (!readListChoice(lists.size(), choice))
        return;
    const size_t idx = static_cast<size_t>(choice - 1);
    FlashCardList& L = lists[idx];
    cout << "Delete list \"" << L.getName() << "\" with " << L.getCards().size()
         << " card(s)? Study logs for those cards will be removed. Type y to confirm: ";
    string confirm;
    getline(cin, confirm);
    if (confirm.size() != 1 || (confirm[0] != 'y' && confirm[0] != 'Y')) {
        cout << "Cancelled.\n";
        return;
    }
    set<Uuid> cardIds;
    for (const Flashcard& c : L.getCards())
        cardIds.insert(c.getId());
    app_.studyLogs.erase(remove_if(app_.studyLogs.begin(), app_.studyLogs.end(),
                                   [&](const StudyLog& log) {
                                       if (log.getUserId() != me->getId())
                                           return false;
                                       return cardIds.count(log.getCardId()) > 0;
                                   }),
                         app_.studyLogs.end());

    lists.erase(lists.begin() + static_cast<ptrdiff_t>(idx));

    FileManager::saveUserFlashCardListsBundle(me->getId(), lists);
    vector<StudyLog> logsForUser;
    for (const StudyLog& sl : app_.studyLogs) {
        if (sl.getUserId() == me->getId())
            logsForUser.push_back(sl);
    }
    FileManager::saveStudyLogs(me->getId(), logsForUser);
    me->recalculateEstimatedLevel(app_.studyLogs);
    FileManager::saveUsers(app_.users);
    cout << "List deleted.\n";
}

void FlashCardListManagement::menuListFlashCardLists() {
    User* me = app_.requireCurrentUser();
    if (!me)
        return;
    int i = 1;
    app_.cleanConsoleBeforeMenu();
    cout << "\n===== List of flash card lists =====\n";
    for (const FlashCardList& L : me->getFlashCardLists()) {
        cout << i++ << ". " << L.getName() << " | " << L.getCards().size() << " card(s), " << L.countDueCards()
             << " due\n";
        if (!L.getDescription().empty())
            cout << "   " << L.getDescription() << "\n";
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
    if (i == 1)
        cout << "(no lists yet)\n";
}
