#include "Managers.h"
#include <fstream>
#include <sstream>

namespace WarehouseCore {

    // ==================== ProductManager ====================

    ProductManager::ProductManager(const string& fileName) : fileName(fileName) {}

    void ProductManager::addProduct(shared_ptr<Product> product) {
        if (!product) {
            throw ValidationException("Передан пустой указатель на товар.");
        }
        for (const auto& existing : products) {
            if (existing && *existing == *product) {
                throw ValidationException("Товар с ID " + to_string(product->getId()) + " уже существует.");
            }
        }
        products.push_back(product);
    }

    shared_ptr<Product> ProductManager::addProduct(const string& name, Unit unit) {
        string cleanName = sanitizeForFile(name);
        if (cleanName.empty()) {
            throw ValidationException("Наименование товара не может быть пустым.");
        }
        auto p = make_shared<Product>(getNextId(), cleanName, unit);
        products.push_back(p);
        return p;
    }

    bool ProductManager::removeProduct(int id) {
        auto it = remove_if(products.begin(), products.end(),
            [id](const shared_ptr<Product>& p) { return p && p->getId() == id; });
        if (it == products.end()) return false;
        products.erase(it, products.end());
        return true;
    }

    shared_ptr<Product> ProductManager::getProductById(int id) const {
        for (const auto& p : products) {
            if (p && p->getId() == id) return p;
        }
        return nullptr;
    }

    shared_ptr<Product> ProductManager::requireProductById(int id) const {
        auto p = getProductById(id);
        if (!p) {
            throw NotFoundException("Товар с ID " + to_string(id) + " не найден.");
        }
        return p;
    }

    vector<shared_ptr<Product>> ProductManager::findByName(const string& query) const {
        string q = toLowerUtf8(trim(query));
        return filterItems(products, [&q](const shared_ptr<Product>& p) {
            return toLowerUtf8(p->getName()).find(q) != string::npos;
        });
    }

    vector<shared_ptr<Product>> ProductManager::filterByUnit(Unit unit) const {
        return filterItems(products, [unit](const shared_ptr<Product>& p) {
            return p->getUnit() == unit;
        });
    }

    vector<shared_ptr<Product>> ProductManager::getSortedById(bool ascending) const {
        return sortItems(products, [ascending](const shared_ptr<Product>& a, const shared_ptr<Product>& b) {
            return ascending ? (a->getId() < b->getId()) : (a->getId() > b->getId());
        });
    }

    vector<shared_ptr<Product>> ProductManager::getSortedByName(bool ascending) const {
        return sortItems(products, [ascending](const shared_ptr<Product>& a, const shared_ptr<Product>& b) {
            return ascending ? (*a < *b) : (*b < *a);
        });
    }

    int ProductManager::getNextId() const {
        int maxId = 0;
        for (const auto& p : products) {
            if (p && p->getId() > maxId) maxId = p->getId();
        }
        return maxId + 1;
    }

    void ProductManager::saveToFile() const {
        ofstream out(fileName);
        if (!out.is_open()) {
            throw FileException("Не удалось открыть файл для записи: " + fileName);
        }
        for (const auto& p : products) {
            if (p) {
                out << *p << "\n";
                if (out.bad()) {
                    throw FileException("Ошибка записи в файл: " + fileName);
                }
            }
        }
        out.close();
    }

    void ProductManager::loadFromFile() {
        ifstream in(fileName);
        if (!in.is_open()) {
            return; // Файл ещё не создан
        }
        products.clear();
        string line;
        while (getline(in, line)) {
            if (trim(line).empty()) continue;
            stringstream ss(line);
            auto p = make_shared<Product>();
            if (ss >> *p) {
                try {
                    addProduct(p);
                }
                catch (const ValidationException&) {
                    continue;
                }
            }
        }
        if (in.bad()) {
            throw FileException("Ошибка чтения из файла: " + fileName);
        }
        in.close();
    }

    // ==================== SupplierManager ====================

    SupplierManager::SupplierManager(const string& fileName) : fileName(fileName) {}

    void SupplierManager::addSupplier(shared_ptr<Supplier> supplier) {
        if (!supplier) {
            throw ValidationException("Передан пустой указатель на поставщика.");
        }
        for (const auto& existing : suppliers) {
            if (existing && *existing == *supplier) {
                throw ValidationException("Поставщик с ID " + to_string(supplier->getId()) + " уже существует.");
            }
        }
        suppliers.push_back(supplier);
    }

    shared_ptr<Supplier> SupplierManager::addSupplier(const string& name) {
        string cleanName = sanitizeForFile(name);
        if (cleanName.empty()) {
            throw ValidationException("Наименование поставщика не может быть пустым.");
        }
        auto s = make_shared<Supplier>(getNextId(), cleanName);
        suppliers.push_back(s);
        return s;
    }

    bool SupplierManager::removeSupplier(int id) {
        auto it = remove_if(suppliers.begin(), suppliers.end(),
            [id](const shared_ptr<Supplier>& s) { return s && s->getId() == id; });
        if (it == suppliers.end()) return false;
        suppliers.erase(it, suppliers.end());
        return true;
    }

    shared_ptr<Supplier> SupplierManager::getSupplierById(int id) const {
        for (const auto& s : suppliers) {
            if (s && s->getId() == id) return s;
        }
        return nullptr;
    }

    shared_ptr<Supplier> SupplierManager::requireSupplierById(int id) const {
        auto s = getSupplierById(id);
        if (!s) {
            throw NotFoundException("Поставщик с ID " + to_string(id) + " не найден.");
        }
        return s;
    }

    vector<shared_ptr<Supplier>> SupplierManager::findByName(const string& query) const {
        string q = toLowerUtf8(trim(query));
        return filterItems(suppliers, [&q](const shared_ptr<Supplier>& s) {
            return toLowerUtf8(s->getName()).find(q) != string::npos;
        });
    }

    vector<shared_ptr<Supplier>> SupplierManager::getSortedById(bool ascending) const {
        return sortItems(suppliers, [ascending](const shared_ptr<Supplier>& a, const shared_ptr<Supplier>& b) {
            return ascending ? (a->getId() < b->getId()) : (a->getId() > b->getId());
        });
    }

    vector<shared_ptr<Supplier>> SupplierManager::getSortedByName(bool ascending) const {
        return sortItems(suppliers, [ascending](const shared_ptr<Supplier>& a, const shared_ptr<Supplier>& b) {
            return ascending ? (*a < *b) : (*b < *a);
        });
    }

    int SupplierManager::getNextId() const {
        int maxId = 0;
        for (const auto& s : suppliers) {
            if (s && s->getId() > maxId) maxId = s->getId();
        }
        return maxId + 1;
    }

    void SupplierManager::saveToFile() const {
        ofstream out(fileName);
        if (!out.is_open()) {
            throw FileException("Не удалось открыть файл для записи: " + fileName);
        }
        for (const auto& s : suppliers) {
            if (s) {
                out << *s << "\n";
                if (out.bad()) {
                    throw FileException("Ошибка записи в файл: " + fileName);
                }
            }
        }
        out.close();
    }

    void SupplierManager::loadFromFile() {
        ifstream in(fileName);
        if (!in.is_open()) {
            return;
        }
        suppliers.clear();
        string line;
        while (getline(in, line)) {
            if (trim(line).empty()) continue;
            stringstream ss(line);
            auto s = make_shared<Supplier>();
            if (ss >> *s) {
                try {
                    addSupplier(s);
                }
                catch (const ValidationException&) {
                    continue;
                }
            }
        }
        if (in.bad()) {
            throw FileException("Ошибка чтения из файла: " + fileName);
        }
        in.close();
    }

} // namespace WarehouseCore
