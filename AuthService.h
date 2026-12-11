#pragma once

#include "Entities.h"
#include <vector>
#include <memory>

namespace WarehouseCore {

    class AuthService {
    private:
        vector<shared_ptr<User>> users;
        shared_ptr<User> currentUser;
        string fileName;

    public:
        explicit AuthService(const string& fileName = "users.txt");

        bool login(const string& username, const string& password);
        void logout();
        bool registerUser(const string& username,
                          const string& password,
                          const string& firstName,
                          const string& lastName,
                          UserRole role = UserRole::User,
                          bool isActive = false);

        bool isLoggedIn() const;
        bool isAdmin() const;
        bool approveRegistration(int userId);
        bool removeUser(int id);

        shared_ptr<User> getCurrentUser() const { return currentUser; }
        shared_ptr<User> getUserById(int id) const;
        shared_ptr<User> requireUserById(int id) const;
        shared_ptr<User> getUserByUsername(const string& username) const;
        const vector<shared_ptr<User>>& getAllUsers() const { return users; }

        int getNextId() const;
        bool isEmpty() const { return users.empty(); }
        void clear() { users.clear(); currentUser.reset(); }

        void saveToFile() const;
        void loadFromFile();
    };

} // namespace WarehouseCore
