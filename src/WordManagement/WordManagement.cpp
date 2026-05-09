#include "WordManagement/WordManagement.h"
#include "App/App.h"
#include "Uuid/Uuid.h"
#include <cctype>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using namespace std;

namespace {

struct FlatEntry {
    FlashCardList* list;
    Flashcard* card;
};

vector<FlatEntry> flattenUserCards(User& u) {
    vector<FlatEntry> out;
    for (FlashCardList& L : u.getFlashCardLists()) {
        for (Flashcard& c : L.getCards())
            out.push_back({&L, &c});
    }
    return out;
}

string trimAscii(const string& in) {
    size_t a = 0;
    while (a < in.size() && isspace(static_cast<unsigned char>(in[a])))
        ++a;
    size_t b = in.size();
    while (b > a && isspace(static_cast<unsigned char>(in[b - 1])))
        --b;
    return in.substr(a, b - a);
}

bool containsIgnoreCase(const string& hay, const string& needle) {
    const string t = trimAscii(needle);
    if (t.empty())
        return true;
    string h;
    h.reserve(hay.size());
    for (unsigned char ch : hay)
        h += static_cast<char>(tolower(ch));
    string n;
    n.reserve(t.size());
    for (unsigned char ch : t)
        n += static_cast<char>(tolower(ch));
    return h.find(n) != string::npos;
}

void printWordTable(const vector<FlatEntry>& entries) {
    cout << "\n#   Word                          List\n";
    cout << "--------------------------------------------\n";
    for (size_t i = 0; i < entries.size(); ++i) {
        const Word& w = entries[i].card->getWord();
        const string& wt = w.getWordText();
        string col = wt.size() > 30 ? wt.substr(0, 27) + "..." : wt;
        cout << (i + 1) << ".  " << col;
        for (size_t pad = col.size(); pad < 32; ++pad)
            cout << ' ';
        cout << entries[i].list->getName() << "\n";
    }
    cout << "Total: " << entries.size() << " card(s)\n";
}

void showDetail(const FlatEntry& e) {
    FlashCardList& L = *e.list;
    Flashcard& c = *e.card;
    const Word& w = c.getWord();

    cout << "\n========== Flash card list ==========\n";
    cout << "Name:        " << L.getName() << "\n";
    cout << "List id:     " << uuidToString(L.getId()) << "\n";
    if (!L.getDescription().empty())
        cout << "Description: " << L.getDescription() << "\n";
    if (!L.getTags().empty()) {
        cout << "Tags:        ";
        for (size_t t = 0; t < L.getTags().size(); ++t) {
            if (t)
                cout << ", ";
            cout << L.getTags()[t];
        }
        cout << "\n";
    }

    cout << "\n========== Flashcard (SRS) ==========\n";
    cout << "Card id:        " << uuidToString(c.getId()) << "\n";
    cout << "Due now:        " << (c.isDue() ? "yes" : "no") << "\n";
    cout << "Next review:    " << c.getNextReviewDate().toString() << "\n";
    cout << "Ease factor:    " << c.getEaseFactor() << "\n";
    cout << "Interval (days):" << c.getInterval() << "\n";
    cout << "Repetitions:    " << c.getRepetitions() << "\n";

    cout << "\n========== Word detail ==========\n";
    w.displayWord();
}

bool pickDetailFromList(const vector<FlatEntry>& entries) {
    if (entries.empty()) {
        cout << "No entries to show.\n";
        return true;
    }
    printWordTable(entries);
    cout << "\nEnter number (1-" << entries.size() << ") for detail, 0 to skip: ";
    int n = 0;
    if (!(cin >> n)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return true;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    if (n == 0)
        return true;
    if (n < 1 || n > static_cast<int>(entries.size())) {
        cout << "Invalid choice.\n";
        return true;
    }
    showDetail(entries[static_cast<size_t>(n - 1)]);
    cout << "\nPress Enter to continue...";
    cout.flush();
    cin.get();
    return true;
}

} // namespace

WordManagement::WordManagement(App& app) : app_(app) {}

void WordManagement::menuWordManagement() {
    User* me = app_.requireCurrentUser();
    if (!me)
        return;
    app_.cleanConsoleBeforeMenu();

    int sub = -1;
    while (sub != 0) {
        vector<FlatEntry> all = flattenUserCards(*me);
        cout << "\n===== Word management =====\n";
        cout << "All lists flattened: " << all.size() << " card(s).\n";
        cout << "1. List all words\n";
        cout << "2. Search word (headword, case - insensitive)\n";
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

        if (all.empty()) {
            cout << "No flash cards yet. Create a list and add cards first.\n";
            cout << "Press Enter to continue...";
            cout.flush();
            cin.get();
            continue;
        }

        if (sub == 1) {
            app_.cleanConsoleBeforeMenu();
            cout << "\n===== All words (flat) =====\n";
            pickDetailFromList(all);
        } else if (sub == 2) {
            app_.cleanConsoleBeforeMenu();
            cout << "Search (substring in word text, empty = show all): ";
            string q;
            getline(cin, q);
            vector<FlatEntry> filtered;
            for (const FlatEntry& e : all) {
                if (containsIgnoreCase(e.card->getWord().getWordText(), q))
                    filtered.push_back(e);
            }
            cout << "\n===== Search results (" << filtered.size() << ") =====\n";
            pickDetailFromList(filtered);
        } else {
            cout << "Unknown option.\n";
        }
    }
}
