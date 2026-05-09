#ifndef FLASH_CARD_MANAGEMENT_H
#define FLASH_CARD_MANAGEMENT_H

class App;

class FlashCardManagement {
    App& app_;

    void menuAddSampleCard();
    void menuUpdateCard();
    void menuDeleteCard();
    void menuStudyList();
    void menuListStats();

public:
    explicit FlashCardManagement(App& app);

    void menuFlashcardManagement();
};

#endif
