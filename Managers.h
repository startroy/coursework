#pragma once

#include "Entities.h"
#include "Repository.h"
#include <vector>
#include <memory>

namespace WarehouseCore {

    class ProductManager {
    private:
        vector<shared_ptr<Product>> products;
        string fileName;

    public:
        explicit ProductManager(const string& fileName = "products.txt");

        void addProduct(shared_ptr<Product> product);
        shared_ptr<Product> addProduct(const string& name, Unit unit);
        bool removeProduct(int id);
        shared_ptr<Product> getProductById(int id) const;
        shared_ptr<Product> requireProductById(int id) const;

        vector<shared_ptr<Product>> findByName(const string& query) const;
        vector<shared_ptr<Product>> filterByUnit(Unit unit) const;
        vector<shared_ptr<Product>> getSortedById(bool ascending = true) const;
        vector<shared_ptr<Product>> getSortedByName(bool ascending = true) const;

        const vector<shared_ptr<Product>>& getAll() const { return products; }
        bool isEmpty() const { return products.empty(); }
        size_t size() const { return products.size(); }
        int getNextId() const;
        void clear() { products.clear(); }

        void saveToFile() const;
        void loadFromFile();
    };

    class SupplierManager {
    private:
        vector<shared_ptr<Supplier>> suppliers;
        string fileName;

    public:
        explicit SupplierManager(const string& fileName = "suppliers.txt");

        void addSupplier(shared_ptr<Supplier> supplier);
        shared_ptr<Supplier> addSupplier(const string& name);
        bool removeSupplier(int id);
        shared_ptr<Supplier> getSupplierById(int id) const;
        shared_ptr<Supplier> requireSupplierById(int id) const;

        vector<shared_ptr<Supplier>> findByName(const string& query) const;
        vector<shared_ptr<Supplier>> getSortedById(bool ascending = true) const;
        vector<shared_ptr<Supplier>> getSortedByName(bool ascending = true) const;

        const vector<shared_ptr<Supplier>>& getAll() const { return suppliers; }
        bool isEmpty() const { return suppliers.empty(); }
        size_t size() const { return suppliers.size(); }
        int getNextId() const;
        void clear() { suppliers.clear(); }

        void saveToFile() const;
        void loadFromFile();
    };

} // namespace WarehouseCore
