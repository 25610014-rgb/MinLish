#ifndef WORD_MANAGEMENT_H
#define WORD_MANAGEMENT_H

class App;

class WordManagement {
    App& app_;

public:
    explicit WordManagement(App& app);

    void menuWordManagement();
};

#endif
