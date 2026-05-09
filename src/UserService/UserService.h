#ifndef USER_SERVICE_H
#define USER_SERVICE_H

class App;

class UserService {
    App& app;

    void menuRegister();
    void menuAdminAddUser();
    void printUserList(bool includeAdmin) const;
    void menuUserManagement();

public:
    explicit UserService(App& app);

    void requireLogin();
    void printCurrentUserInfo() const;
    void menuLogout();
    void menuUserAccount();
    bool isCurrentUserAdmin() const;
};

#endif
