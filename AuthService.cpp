#include "AuthService.h"
#include <fstream>
#include <sstream>

namespace WarehouseCore {

    AuthService::AuthService(const string& fileName)
        : currentUser(nullptr), fileName(fileName) {}

    bool AuthService::login(const string& username, const string& password) {
        string cleanUser = trim(username);
        for (const auto& u : users) {
            if (u && u->getUsername() == cleanUser) {
                if (!PasswordHasher::verifyPassword(password, u->getPasswordHash())) {
                    throw AuthException("Неверный пароль.");
                }
                if (!u->canView()) {
                    throw AuthException("Учётная запись ожидает подтверждения администратором.");
                }
                currentUser = u;
                return true;
            }
        }
        throw AuthException("Пользователь с логином \"" + cleanUser + "\" не найден.");
    }

    void AuthService::logout() {
        currentUser.reset();
    }

    bool AuthService::registerUser(const string& username,
                                   const string& password,
                                   const string& firstName,
                                   const string& lastName,
                                   UserRole role,
                                   bool isActive) {
        string cleanUser = sanitizeForFile(username);
        if (cleanUser.empty() || password.empty()) {
            throw ValidationException("Логин и пароль не могут быть пустыми.");
        }
        if (getUserByUsername(cleanUser) != nullptr) {
            throw ValidationException("Пользователь с таким логином уже существует.");
        }
        string hashed = PasswordHasher::hashPassword(password);
        auto newUser = make_shared<User>(getNextId(), cleanUser, hashed,
                                         sanitizeForFile(firstName),
                                         sanitizeForFile(lastName),
                                         role, isActive);
        users.push_back(newUser);
        return true;
    }

    bool AuthService::isLoggedIn() const {
        return currentUser != nullptr;
    }

    bool AuthService::isAdmin() const {
        return currentUser && currentUser->canEdit();
    }

    bool AuthService::approveRegistration(int userId) {
        auto u = getUserById(userId);
        if (!u) return false;
        u->setActive(true);
        return true;
    }

    bool AuthService::removeUser(int id) {
        if (currentUser && currentUser->getId() == id) {
            throw AuthException("Нельзя удалить текущего авторизованного пользователя.");
        }
        auto it = remove_if(users.begin(), users.end(),
            [id](const shared_ptr<User>& u) { return u && u->getId() == id; });
        if (it == users.end()) return false;
        users.erase(it, users.end());
        return true;
    }

    shared_ptr<User> AuthService::getUserById(int id) const {
        for (const auto& u : users) {
            if (u && u->getId() == id) return u;
        }
        return nullptr;
    }

    shared_ptr<User> AuthService::requireUserById(int id) const {
        auto u = getUserById(id);
        if (!u) {
            throw NotFoundException("Пользователь с ID " + to_string(id) + " не найден.");
        }
        return u;
    }

    shared_ptr<User> AuthService::getUserByUsername(const string& username) const {
        for (const auto& u : users) {
            if (u && u->getUsername() == username) return u;
        }
        return nullptr;
    }

    int AuthService::getNextId() const {
        int maxId = 0;
        for (const auto& u : users) {
            if (u && u->getId() > maxId) maxId = u->getId();
        }
        return maxId + 1;
    }

    void AuthService::saveToFile() const {
        ofstream out(fileName);
        if (!out.is_open()) {
            throw FileException("Не удалось открыть файл для записи: " + fileName);
        }
        for (const auto& u : users) {
            if (u) {
                out << *u << "\n";
                if (out.bad()) {
                    throw FileException("Ошибка записи в файл: " + fileName);
                }
            }
        }
        out.close();
    }

    void AuthService::loadFromFile() {
        ifstream in(fileName);
        if (!in.is_open()) {
            return;
        }
        users.clear();
        string line;
        while (getline(in, line)) {
            if (trim(line).empty()) continue;
            stringstream ss(line);
            auto u = make_shared<User>();
            if (ss >> *u) {
                if (!getUserById(u->getId()) && !getUserByUsername(u->getUsername())) {
                    users.push_back(u);
                }
            }
        }
        if (in.bad()) {
            throw FileException("Ошибка чтения из файла: " + fileName);
        }
        in.close();
    }

} // namespace WarehouseCore
