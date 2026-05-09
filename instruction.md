# Project: MinLish - English Vocabulary Learning App (OOP Focus)

## 1. Project Overview
Build a vocabulary learning application named **MinLish** based on the provided UML design. The app uses Flashcards and Spaced Repetition logic to help users memorize words efficiently.

## 2. Core OOP Requirements
- **Encapsulation:** All fields (id, name, email, etc.) must be private. Use appropriate Getters/Setters or Properties.
- **Relationship Management:**
    - **Composition:** `App` contains a list of `User`.
    - **Aggregation:** `User` owns multiple `FlashCardList`.
    - **Composition:** `FlashCardList` contains multiple `Flashcard`.
    - **Association:** `Flashcard` links to a `Word` and `StudyLog` tracks interactions between `User` and `Flashcard`.
- **Data Persistence:** Implement `saveData()` and `loadUsers()` to handle JSON/Text file storage.

## 3. Class Specifications (Based on MinLish Diagram)

### 3.1. App (System Controller)
- **Attributes:** `users: vector<User>`, `currentUser: User`.
- **Methods:** `register()`, `login()`, `logout()`, `run()`, `saveData()`, `loadUsers()`.

### 3.2. User
- **Attributes:** `id`, `name`, `email`, `password`, `target` (e.g., IELTS), `level`, `streak`, `flashCardLists: vector<FlashCardList>`.
- **Methods:** `viewProgress()`, `study(FlashCardList& list)`.

### 3.3. FlashCardList
- **Attributes:** `id`, `name`, `cards: vector<Flashcard>`.
- **Methods:** `addCard()`, `removeCard()`, `viewProcess()`.

### 3.4. Flashcard (SRS Core)
- **Attributes:** `id`, `easeFactor` (double), `interval` (int), `repetitions` (int), `nextReviewDate` (DateTime), `word: Word`.
- **Methods:** `updateStats(int quality)` - Implements SM-2 algorithm logic.

### 3.5. Word (Content)
- **Attributes:** `id`, `wordText`, `pronunciation`, `description`, `meaning`, `example`, `collocation`, `relatedWords: string[]`, `note`.
- **Methods:** `displayWord()`.

### 3.6. StudyLog (Analytics)
- **Attributes:** `id`, `card: Flashcard`, `user: User`, `date: DateTime`, `rating: string`, `responseTime: int`.
- **Methods:** `saveLog()`, `getDailyProgress()`, `calculateRetentionRate()`.

## 4. Implementation Roadmap for Cursor

### Phase 1: Foundation & Models
- Implement `Word` and `Flashcard` classes with full attributes.
- Set default `easeFactor = 2.5` and `interval = 0` for new Flashcards.

### Phase 2: User & FlashCardList Management
- Implement `User` and `FlashCardList` classes.
- Ensure `FlashCardList` can store and manage a list of `Flashcard`.

### Phase 3: SM-2 Spaced Repetition Logic
- Implement `updateStats(int quality)` in `Flashcard`:
    - Quality: 0 (Again), 1 (Hard), 2 (Good), 3 (Easy).
    - Calculate new `interval` and `easeFactor` based on SM-2 formula.
    - Update `nextReviewDate`.

### Phase 4: App Controller & Storage
- Implement `App` class to handle the main program loop.
- Create `saveData()` and `loadUsers()` using a file handler (JSON is recommended).

### Phase 5: Study Workflow & Logs
- Implement the `study()` session: Filter cards where `nextReviewDate <= Now`.
- Record every session into `StudyLog`.

## 5. Technical Instructions for Cursor
- Use English for all code symbols (classes, methods, variables).
- [cite_start]Ensure strictly private attributes[cite: 89, 101, 116, 127, 135].
- Follow SOLID principles, especially Single Responsibility for `FileManager` and `App`.