#include "systems/Auth.h"
#include <fstream>

unsigned long long hashText(const std::string& s) {
    std::string x = "heist#" + s + "#planner";
    unsigned long long h = 5381;
    for (size_t i = 0; i < x.size(); i++) h = h * 33 + (unsigned char)x[i];
    return h;
}

static bool validName(const std::string& s) {
    if (s.size() < 3 || s.size() > 16) return false;
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (c == '_');
        if (!ok) return false;
    }
    return true;
}

int AuthService::countAdmins() const {
    int n = users_.size(); if (n == 0) return 0;
    std::string* ks = new std::string[n];
    int m = users_.keys(ks, n);
    int c = 0;
    for (int i = 0; i < m; i++) {
        User u;
        if (users_.get(ks[i], u) && u.role == ROLE_ADMIN && !u.banned) c++;
    }
    delete[] ks;
    return c;
}

bool AuthService::load(const char* path) {
    path_ = path; users_.clear();
    std::ifstream f(path);
    if (f.is_open()) {
        std::string name; unsigned long long ph, rh; int role, banned;
        while (f >> name >> ph >> rh >> role >> banned) {
            if (role < 0 || role > 2) continue;
            User u; u.name = name; u.passHash = ph; u.recoveryHash = rh; u.role = (Role)role; u.banned = (banned != 0);
            users_.put(name, u);
        }
        f.close();
    }
    if (users_.size() == 0) {
        User a; a.name = "admin"; a.passHash = hashText("admin123"); a.recoveryHash = hashText("admin"); a.role = ROLE_ADMIN; a.banned = false;
        users_.put("admin", a);
        return save();
    }
    return true;
}

bool AuthService::registerUser(const std::string& name, const std::string& pass, Role role, const std::string& recovery, std::string& err) {
    if (!validName(name)) { err = "username must be 3 to 16 letters, digits or underscore"; return false; }
    if (users_.contains(name)) { err = "username already taken"; return false; }
    if (role != ROLE_MASTERMIND && role != ROLE_CHIEF) { err = "role must be Mastermind or Chief"; return false; }
    if (pass.size() < 6) { err = "password must be at least 6 characters"; return false; }
    if (recovery.size() < 3) { err = "recovery word must be at least 3 characters"; return false; }
    User u; u.name = name; u.passHash = hashText(pass); u.recoveryHash = hashText(recovery); u.role = role; u.banned = false;
    users_.put(name, u);
    if (!save()) { users_.remove(name); err = "could not save the users file"; return false; }
    err = ""; return true;
}

bool AuthService::login(const std::string& name, const std::string& pass, User& out, std::string& err) {
    User u;
    if (!users_.get(name, u) || u.passHash != hashText(pass)) { err = "wrong username or password"; return false; }
    if (u.banned) { err = "this account is banned"; return false; }
    out = u; err = ""; return true;
}

bool AuthService::recover(const std::string& name, const std::string& recovery, const std::string& newPass, std::string& err) {
    User u;
    if (!users_.get(name, u) || u.recoveryHash != hashText(recovery)) { err = "wrong username or recovery word"; return false; }
    if (newPass.size() < 6) { err = "new password must be at least 6 characters"; return false; }
    u.passHash = hashText(newPass); users_.put(name, u);
    if (!save()) { err = "could not save the users file"; return false; }
    err = ""; return true;
}

bool AuthService::setRole(const std::string& name, Role r) {
    User u; if (!users_.get(name, u)) return false;
    if (u.role == ROLE_ADMIN && r != ROLE_ADMIN && !u.banned && countAdmins() <= 1) return false;
    u.role = r; users_.put(name, u); return save();
}

bool AuthService::ban(const std::string& name, bool on) {
    User u; if (!users_.get(name, u)) return false;
    if (on && u.role == ROLE_ADMIN && !u.banned && countAdmins() <= 1) return false;
    u.banned = on; users_.put(name, u); return save();
}

bool AuthService::removeUser(const std::string& name) {
    User u; if (!users_.get(name, u)) return false;
    if (u.role == ROLE_ADMIN && !u.banned && countAdmins() <= 1) return false;
    users_.remove(name); return save();
}

int AuthService::listUsers(User* out, int max) const {
    int n = users_.size(); if (n == 0 || max <= 0) return 0;
    std::string* ks = new std::string[n]; int m = users_.keys(ks, n); int c = 0;
    for (int i = 0; i < m && c < max; i++) { User u; if (users_.get(ks[i], u)) out[c++] = u; }
    delete[] ks; return c;
}

bool AuthService::save() const {
    std::ofstream f(path_.c_str()); if (!f.is_open()) return false;
    int n = users_.size();
    if (n > 0) {
        std::string* ks = new std::string[n]; int m = users_.keys(ks, n);
        for (int i = 0; i < m; i++) {
            User u; if (!users_.get(ks[i], u)) continue;
            int b = 0; if (u.banned) b = 1;
            f << u.name << ' ' << u.passHash << ' ' << u.recoveryHash << ' ' << (int)u.role << ' ' << b << "\n";
        }
        delete[] ks;
    }
    f.close(); return !f.fail();
}