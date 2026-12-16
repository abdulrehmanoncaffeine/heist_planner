#pragma once
#include <string>
#include "ds/HashMap.h"

enum Role { ROLE_MASTERMIND, ROLE_CHIEF, ROLE_ADMIN };
struct User { std::string name; unsigned long long passHash = 0, recoveryHash = 0; Role role = ROLE_MASTERMIND; bool banned = false; };
unsigned long long hashText(const std::string& s);

class AuthService {
public:
    bool load(const char* path);
    bool registerUser(const std::string& name, const std::string& pass, Role role, const std::string& recovery, std::string& err);
    bool login(const std::string& name, const std::string& pass, User& out, std::string& err);
    bool recover(const std::string& name, const std::string& recovery, const std::string& newPass, std::string& err);
    bool setRole(const std::string& name, Role r);
    bool ban(const std::string& name, bool on);
    bool removeUser(const std::string& name);
    int  listUsers(User* out, int max) const;
    bool save() const;
private:
    HashMap<User> users_; std::string path_;
    int countAdmins() const;
};