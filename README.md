# MinLish

A console-based English vocabulary learning app with an **object-oriented** design. Users manage **flashcard** decks, review on a **spaced repetition** schedule (SM-2–style logic in code), and track progress via **study logs** (`StudyLog`).

---

## 1. Application overview

- **Goal:** Memorize vocabulary through flashcards, smart review scheduling, and rich context (examples, collocations, related words).
- **Typical flow:** Register / sign in → create flashcard lists → add cards (each wraps a `Word`) → study by list or **Daily reminder** (due cards) → open **Progress** / **Dashboard**.
- **Estimated level:** `User::estimatedLevel` (Beginner / Intermediate / Advanced) is recomputed from review history in `StudyLog`.
- **Persistence:** Users, per-user list bundles, and study logs are stored under `data/` as JSON.

---

## 2. Tech stack

| Area | Technology |
|------|------------|
| Language | C++17 |
| Build | `g++` (see `.vscode/tasks.json`) |
| JSON | [nlohmann/json](https://github.com/nlohmann/json) (`third_party/nlohmann/json.hpp`) |
| Filesystem | C++17 `<filesystem>` |
| Time / IDs | `helper/DateTime`, `helper/Uuid` |
| UI | Console (`iostream`); Windows console UTF-8 setup in `main.cpp` |

---

## 3. Repository layout

```
MinLish/
├── main.cpp                 # Entry point; runs App
├── data/                    # Runtime JSON data (optional to commit fully)
├── helper/                  # DateTime, Uuid
├── src/
│   ├── App/                 # Main loop, menus, daily reminder
│   ├── User/                # User, streak, level, study()
│   ├── UserService/         # Register, login, account menus
│   ├── FlashCardList/       # Deck of cards
│   ├── Flashcard/           # SRS: ease, interval, nextReviewDate, updateStats
│   ├── Word/                # Lexical content (meaning, example, IPA, …)
│   ├── StudyLog/            # One log row per review rating
│   ├── FileManager/         # JSON load/save (users, list bundles, logs)
│   ├── FlashCardListManagement/
│   ├── FlashCardManagement/
│   └── WordManagement/      # Browse / search / detail across all lists
├── third_party/             # Header-only JSON library
├── instruction.md           # OOP spec / roadmap reference
├── DATA.md                  # Sample content ideas (words / lists)
└── MinLish.drawio           # Diagrams (if present)
```

For file naming and formats, see `DATA.md` (sample content) and `FileManager` / `FileManager.h`.

---

## 4. Usage

### 4.1 Build

From the project root (where `main.cpp` lives):

```bash
g++ -std=c++17 -g -Wall -Wextra -I./src -I./helper -I./third_party ^
  main.cpp ^
  src/App/App.cpp src/User/User.cpp src/FlashCardList/FlashCardList.cpp ^
  src/Flashcard/Flashcard.cpp src/Word/Word.cpp helper/DateTime/DateTime.cpp ^
  src/StudyLog/StudyLog.cpp src/FileManager/FileManager.cpp ^
  src/FlashCardManagement/FlashCardManagement.cpp ^
  src/FlashCardListManagement/FlashCardListManagement.cpp ^
  src/UserService/UserService.cpp src/WordManagement/WordManagement.cpp ^
  -o main.exe
```

On **Linux / macOS**, replace `^` with `\` or use a single line; rename the output to `./main` if you prefer.

You can also run the **build** task in VS Code (`.vscode/tasks.json`).

### 4.2 Run

- **Windows:** run `main.exe` from the project root so the relative `data/` path resolves.
- Prefer a **UTF-8** terminal (`chcp 65001` in CMD) when entering IPA or other Unicode.

### 4.3 Main menu (after login)

1. **Flashcard list management** — create / edit / delete / list decks.  
2. **Flashcard management** — add cards, study a list, update / delete cards.  
3. **Word management** — browse, search, and open word details across lists.  
4. **Daily reminder** — shown only when at least one card is due (`nextReviewDate`); reviews the due queue.  
5. **View my progress** — streak, retention, etc.  
6. **Dashboard** — aggregate stats.  
7. **User & account** — profile / logout.  
0. **Exit** — quits (data is saved according to the app flow).

On first entry, if you have due cards, the app may ask whether to start the daily reminder session immediately.

### 4.4 Data files

- `data/` holds `user.json`, `flash_card_list_<userId>.json`, `study_logs_<userId>.json` (exact names follow `FileManager`; see `FileManager.h`).  
- Back up `data/` regularly for real use.

---

Built for an **OOP / object-oriented design** course (HCMUTE): encapsulation, relationships between classes, and separation of concerns (`FileManager`, `*Management` classes coordinating menus on `App`).
"# MinLish" 
