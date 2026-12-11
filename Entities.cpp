#include "Entities.h"
#include <iomanip>
#include <sstream>

namespace WarehouseCore {

    // ==================== PasswordHasher ====================

    string PasswordHasher::hashPassword(const string& password) {
        // Детерминированный полиномиальный хэш (FNV-1a 64-bit) с солью
        const unsigned long long fnvOffset = 14695981039346656037ULL;
        const unsigned long long fnvPrime = 1099511628211ULL;
        unsigned long long hash = fnvOffset;
        string salted = "WH_SALT_2026_" + password;
        for (unsigned char c : salted) {
            hash ^= c;
            hash *= fnvPrime;
        }
        stringstream ss;
        ss << hex << setw(16) << setfill('0') << hash;
        return ss.str();
    }

    bool PasswordHasher::verifyPassword(const string& password, const string& hash) {
        return hashPassword(password) == hash;
    }

    // ==================== AuditLog (динамическое выделение памяти) ====================

    AuditLog::AuditLog(size_t initialCapacity)
        : capacity(initialCapacity > 0 ? initialCapacity : 8), count(0) {
        entries = new string[capacity];
    }

    AuditLog::AuditLog(const AuditLog& other)
        : capacity(other.capacity), count(other.count) {
        entries = new string[capacity];
        for (size_t i = 0; i < count; ++i) {
            entries[i] = other.entries[i];
        }
    }

    AuditLog& AuditLog::operator=(const AuditLog& other) {
        if (this == &other) return *this;
        string* newEntries = new string[other.capacity];
        for (size_t i = 0; i < other.count; ++i) {
            newEntries[i] = other.entries[i];
        }
        delete[] entries;
        entries = newEntries;
        capacity = other.capacity;
        count = other.count;
        return *this;
    }

    AuditLog::~AuditLog() {
        delete[] entries;
        entries = nullptr;
    }

    void AuditLog::resize(size_t newCapacity) {
        string* newEntries = new string[newCapacity];
        for (size_t i = 0; i < count; ++i) {
            newEntries[i] = entries[i];
        }
        delete[] entries;
        entries = newEntries;
        capacity = newCapacity;
    }

    void AuditLog::addEntry(const string& entry) {
        if (count >= capacity) {
            resize(capacity * 2);
        }
        entries[count++] = entry;
    }

    void AuditLog::printAll() const {
        if (count == 0) {
            cout << "Журнал событий пуст.\n";
            return;
        }
        cout << "\n=== Журнал операций склада (" << count << ") ===\n";
        for (size_t i = 0; i < count; ++i) {
            cout << " [" << (i + 1) << "] " << entries[i] << "\n";
        }
    }

    // ==================== Entity ====================

    int Entity::totalEntitiesCreated = 0;

    Entity::Entity(int id) : id(id) {
        ++totalEntitiesCreated;
    }

    void printEntityAudit(const Entity& e) {
        cout << "[Аудит] Тип: " << e.getEntityType() << ", ID: " << e.id << "\n";
    }

    // ==================== NamedEntity ====================

    NamedEntity::NamedEntity(int id, const string& name)
        : Entity(id), name(name) {}

    // ==================== Person ====================

    Person::Person(int id, const string& firstName, const string& lastName)
        : Entity(id), firstName(firstName), lastName(lastName) {}

    string Person::getFullName() const {
        return lastName + " " + firstName;
    }

    // ==================== Product ====================

    Product::Product(int id, const string& name, Unit unit)
        : NamedEntity(id, name), unit(unit) {}

    void Product::print() const {
        cout << "| " << padLeftUtf8(to_string(id), 4)
             << " | " << padRightUtf8(name, 34)
             << " | " << padRightUtf8(unitToString(unit), 8) << " |\n";
    }

    string Product::toFileString() const {
        return to_string(id) + "|" + sanitizeForFile(name) + "|" + to_string(static_cast<int>(unit));
    }

    bool Product::operator==(const Product& other) const {
        return id == other.id;
    }

    bool Product::operator<(const Product& other) const {
        return toLowerUtf8(name) < toLowerUtf8(other.name);
    }

    ostream& operator<<(ostream& os, const Product& p) {
        os << p.toFileString();
        return os;
    }

    istream& operator>>(istream& is, Product& p) {
        string line;
        if (!getline(is, line) || trim(line).empty()) {
            is.setstate(ios::failbit);
            return is;
        }
        stringstream ss(line);
        string idStr, nameStr, unitStr;
        if (!getline(ss, idStr, '|') || !getline(ss, nameStr, '|') || !getline(ss, unitStr)) {
            is.setstate(ios::failbit);
            return is;
        }
        try {
            string idClean = trim(idStr);
            string unitClean = trim(unitStr);
            size_t posId = 0, posUnit = 0;
            int parsedId = stoi(idClean, &posId);
            int parsedUnit = stoi(unitClean, &posUnit);
            if (posId != idClean.size() || posUnit != unitClean.size() || parsedId <= 0) {
                is.setstate(ios::failbit);
                return is;
            }
            p.id = parsedId;
            p.name = nameStr;
            p.unit = intToUnit(parsedUnit);
        }
        catch (const exception&) {
            is.setstate(ios::failbit);
        }
        return is;
    }

    // ==================== Supplier ====================

    Supplier::Supplier(int id, const string& name)
        : NamedEntity(id, name) {}

    void Supplier::print() const {
        cout << "| " << padLeftUtf8(to_string(id), 4)
             << " | " << padRightUtf8(name, 42) << " |\n";
    }

    string Supplier::toFileString() const {
        return to_string(id) + "|" + sanitizeForFile(name);
    }

    bool Supplier::operator==(const Supplier& other) const {
        return id == other.id;
    }

    bool Supplier::operator<(const Supplier& other) const {
        return toLowerUtf8(name) < toLowerUtf8(other.name);
    }

    ostream& operator<<(ostream& os, const Supplier& s) {
        os << s.toFileString();
        return os;
    }

    istream& operator>>(istream& is, Supplier& s) {
        string line;
        if (!getline(is, line) || trim(line).empty()) {
            is.setstate(ios::failbit);
            return is;
        }
        stringstream ss(line);
        string idStr, nameStr;
        if (!getline(ss, idStr, '|') || !getline(ss, nameStr)) {
            is.setstate(ios::failbit);
            return is;
        }
        try {
            string idClean = trim(idStr);
            size_t posId = 0;
            int parsedId = stoi(idClean, &posId);
            if (posId != idClean.size() || parsedId <= 0) {
                is.setstate(ios::failbit);
                return is;
            }
            s.id = parsedId;
            s.name = nameStr;
        }
        catch (const exception&) {
            is.setstate(ios::failbit);
        }
        return is;
    }

    // ==================== User ====================

    User::User(int id,
               const string& username,
               const string& passwordHash,
               const string& firstName,
               const string& lastName,
               UserRole role,
               bool isActive)
        : Person(id, firstName, lastName),
          username(username),
          password(passwordHash),
          role(role),
          isActive(isActive) {}

    string User::getFullName() const {
        return firstName + " " + lastName;
    }

    bool User::isAdmin() const {
        return role == UserRole::Admin;
    }

    bool User::canView() const {
        return isActive;
    }

    bool User::canEdit() const {
        return isActive && role == UserRole::Admin;
    }

    void User::print() const {
        cout << "| " << padLeftUtf8(to_string(id), 4)
             << " | " << padRightUtf8(username, 15)
             << " | " << padRightUtf8(getFullName(), 24)
             << " | " << padRightUtf8(roleToString(role), 14)
             << " | " << padRightUtf8(isActive ? "Активен" : "Ожидает", 9) << " |\n";
    }

    string User::toFileString() const {
        return to_string(id) + "|" + sanitizeForFile(username) + "|" + password + "|"
             + sanitizeForFile(firstName) + "|" + sanitizeForFile(lastName) + "|"
             + to_string(static_cast<int>(role)) + "|" + (isActive ? "1" : "0");
    }

    ostream& operator<<(ostream& os, const User& u) {
        os << u.toFileString();
        return os;
    }

    istream& operator>>(istream& is, User& u) {
        string line;
        if (!getline(is, line) || trim(line).empty()) {
            is.setstate(ios::failbit);
            return is;
        }
        stringstream ss(line);
        string idStr, uname, pass, fn, ln, roleStr, activeStr;
        if (!getline(ss, idStr, '|') || !getline(ss, uname, '|') ||
            !getline(ss, pass, '|') || !getline(ss, fn, '|') ||
            !getline(ss, ln, '|') || !getline(ss, roleStr, '|') ||
            !getline(ss, activeStr)) {
            is.setstate(ios::failbit);
            return is;
        }
        try {
            string idClean = trim(idStr);
            string roleClean = trim(roleStr);
            string activeClean = trim(activeStr);
            size_t posId = 0, posRole = 0, posActive = 0;
            int parsedId = stoi(idClean, &posId);
            int parsedRole = stoi(roleClean, &posRole);
            int parsedActive = stoi(activeClean, &posActive);
            if (posId != idClean.size() || posRole != roleClean.size() ||
                posActive != activeClean.size() || parsedId <= 0) {
                is.setstate(ios::failbit);
                return is;
            }
            u.id = parsedId;
            u.username = uname;
            u.password = pass;
            u.firstName = fn;
            u.lastName = ln;
            u.role = (parsedRole == 1) ? UserRole::Admin : UserRole::User;
            u.isActive = (parsedActive != 0);
        }
        catch (const exception&) {
            is.setstate(ios::failbit);
        }
        return is;
    }

    // ==================== Batch ====================

    Batch::Batch(int id,
                 shared_ptr<Product> product,
                 shared_ptr<Supplier> supplier,
                 int quantity,
                 const string& arrivalDate)
        : Entity(id), product(product), supplier(supplier),
          quantity(quantity), arrivalDate(arrivalDate) {}

    Batch Batch::operator+(int extraQuantity) const {
        if (quantity + extraQuantity <= 0) {
            throw ValidationException("Итоговое количество в поставке должно быть больше нуля.");
        }
        return Batch(id, product, supplier, quantity + extraQuantity, arrivalDate);
    }

    bool Batch::operator<(const Batch& other) const {
        return quantity < other.quantity;
    }

    void Batch::print() const {
        string prodName = product ? product->getName() : "<удалён>";
        string unitStr = product ? unitToString(product->getUnit()) : "-";
        string suppName = supplier ? supplier->getName() : "<удалён>";

        cout << "| " << padLeftUtf8(to_string(id), 4)
             << " | " << padRightUtf8(prodName, 24)
             << " | " << padRightUtf8(suppName, 22)
             << " | " << padLeftUtf8(to_string(quantity), 7)
             << " | " << padRightUtf8(unitStr, 5)
             << " | " << padRightUtf8(arrivalDate, 10) << " |\n";
    }

    string Batch::toFileString() const {
        int prodId = product ? product->getId() : 0;
        int suppId = supplier ? supplier->getId() : 0;
        return to_string(id) + "|" + to_string(prodId) + "|" + to_string(suppId) + "|"
             + to_string(quantity) + "|" + sanitizeForFile(arrivalDate);
    }

    ostream& operator<<(ostream& os, const Batch& b) {
        os << b.toFileString();
        return os;
    }

} // namespace WarehouseCore
