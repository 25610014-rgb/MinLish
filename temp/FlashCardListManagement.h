#ifndef FLASH_CARD_LIST_MANAGEMENT_H
#define FLASH_CARD_LIST_MANAGEMENT_H

class App;

class FlashCardListManagement {
    App& app_;

    void menuCreateFlashCardList();
    void menuUpdateFlashCardList();
    void menuDeleteFlashCardList();
    void menuListFlashCardLists();

public:
    explicit FlashCardListManagement(App& app);

    void menuFlashcardListManagement();
};

#endif
