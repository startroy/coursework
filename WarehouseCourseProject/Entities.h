#pragma once

#include "Common.h"
#include <memory>

namespace WarehouseCore {

    // Уровень 1: Абстрактный базовый класс
    class Entity {
    protected:
        int id;
        static int totalEntitiesCreated;

    public:
        explicit Entity(int id = 0);
        virtual ~Entity() = default;

        inline int getId() const { return id; }
        inline void setId(int newId) { id = newId; }

        static int getTotalEntitiesCreated() { return totalEntitiesCreated; }

        virtual void print() const = 0;
        virtual string toFileString() const = 0;
        virtual string getEntityType() const = 0;

        friend void printEntityAudit(const Entity& e);
    };

    // Уровень 2: Именованная сущность
    class NamedEntity : public Entity {
    protected:
        string name;

    public:
        NamedEntity(int id = 0, const string& name = "");
        virtual ~NamedEntity() = default;

        inline const string& getName() const { return name; }
        inline void setName(const string& newName) { name = newName; }
    };

    // Уровень 2: Базовый класс человека
    class Person : public Entity {
    protected:
        string firstName;
        string lastName;

    public:
        Person(int id = 0, const string& firstName = "", const string& lastName = "");
        virtual ~Person() = default;

        inline const string& getFirstName() const { return firstName; }
        inline const string& getLastName() const { return lastName; }
        inline void setFirstName(const string& fn) { firstName = fn; }
        inline void setLastName(const string& ln) { lastName = ln; }

        virtual string getFullName() const;
    };

    // Уровень 3: Товар
    class Product : public NamedEntity {
    private:
        Unit unit;

    public:
        Product(int id = 0, const string& name = "", Unit unit = Unit::Pieces);

        inline Unit getUnit() const { return unit; }
        inline void setUnit(Unit newUnit) { unit = newUnit; }

        void print() const override;
        string toFileString() const override;
        string getEntityType() const override { return "Product"; }

        bool operator==(const Product& other) const;
        bool operator<(const Product& other) const;

        friend ostream& operator<<(ostream& os, const Product& p);
        friend istream& operator>>(istream& is, Product& p);
    };

    // Уровень 3: Поставщик
    class Supplier : public NamedEntity {
    public:
        Supplier(int id = 0, const string& name = "");

        void print() const override;
        string toFileString() const override;
        string getEntityType() const override { return "Supplier"; }

        bool operator==(const Supplier& other) const;
        bool operator<(const Supplier& other) const;

        friend ostream& operator<<(ostream& os, const Supplier& s);
        friend istream& operator>>(istream& is, Supplier& s);
    };

    // Уровень 3: Пользователь системы
    class User : public Person {
    private:
        string username;
        string password; // Хранится в виде хэша
        UserRole role;
        bool isActive;

    public:
        User(int id = 0,
             const string& username = "",
             const string& passwordHash = "",
             const string& firstName = "",
             const string& lastName = "",
             UserRole role = UserRole::User,
             bool isActive = false);

        inline const string& getUsername() const { return username; }
        inline const string& getPasswordHash() const { return password; }
        inline UserRole getRole() const { return role; }
        inline bool getIsActive() const { return isActive; }

        inline void setUsername(const string& u) { username = u; }
        inline void setPasswordHash(const string& p) { password = p; }
        inline void setRole(UserRole r) { role = r; }
        inline void setActive(bool active) { isActive = active; }

        string getFullName() const override;
        bool isAdmin() const;
        bool canView() const;
        bool canEdit() const;

        void print() const override;
        string toFileString() const override;
        string getEntityType() const override { return "User"; }

        friend ostream& operator<<(ostream& os, const User& u);
        friend istream& operator>>(istream& is, User& u);
    };

    // Уровень 2: Поставка (партия товара)
    class Batch : public Entity {
    private:
        shared_ptr<Product> product;
        shared_ptr<Supplier> supplier;
        int quantity;
        string arrivalDate;

    public:
        Batch(int id = 0,
              shared_ptr<Product> product = nullptr,
              shared_ptr<Supplier> supplier = nullptr,
              int quantity = 0,
              const string& arrivalDate = "04.12.2026");

        inline shared_ptr<Product> getProduct() const { return product; }
        inline shared_ptr<Supplier> getSupplier() const { return supplier; }
        inline int getQuantity() const { return quantity; }
        inline const string& getArrivalDate() const { return arrivalDate; }

        inline void setProduct(shared_ptr<Product> p) { product = p; }
        inline void setSupplier(shared_ptr<Supplier> s) { supplier = s; }
        inline void setQuantity(int q) { quantity = q; }
        inline void setArrivalDate(const string& d) { arrivalDate = d; }

        Batch operator+(int extraQuantity) const;
        bool operator<(const Batch& other) const;

        void print() const override;
        string toFileString() const override;
        string getEntityType() const override { return "Batch"; }

        friend ostream& operator<<(ostream& os, const Batch& b);
    };

} // namespace WarehouseCore
