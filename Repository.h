#pragma once

#include "Entities.h"
#include <fstream>
#include <vector>
#include <memory>
#include <algorithm>

namespace WarehouseCore {

    class ProductManager;
    class SupplierManager;

    // Шаблонный абстрактный класс репозитория
    template <typename T>
    class Repository {
    protected:
        vector<shared_ptr<T>> items;
        string fileName;

    public:
        explicit Repository(const string& fileName = "data.txt") : fileName(fileName) {}
        virtual ~Repository() = default;

        virtual void addItem(shared_ptr<T> item) {
            if (!item) {
                throw ValidationException("Невозможно добавить пустой элемент.");
            }
            if (getItemById(item->getId()) != nullptr) {
                throw ValidationException("Элемент с ID " + to_string(item->getId()) + " уже существует.");
            }
            items.push_back(item);
        }

        virtual bool removeItem(int id) {
            auto it = remove_if(items.begin(), items.end(),
                [id](const shared_ptr<T>& item) { return item && item->getId() == id; });
            if (it == items.end()) return false;
            items.erase(it, items.end());
            return true;
        }

        virtual shared_ptr<T> getItemById(int id) const {
            for (const auto& item : items) {
                if (item && item->getId() == id) return item;
            }
            return nullptr;
        }

        virtual shared_ptr<T> getItemByIdOrThrow(int id) const {
            auto item = getItemById(id);
            if (!item) {
                throw NotFoundException("Запись с ID " + to_string(id) + " не найдена.");
            }
            return item;
        }

        // Шаблонные методы класса (паттерн Стратегия)
        template <typename Predicate>
        vector<shared_ptr<T>> findWhere(Predicate pred) const {
            vector<shared_ptr<T>> result;
            for (const auto& item : items) {
                if (item && pred(item)) {
                    result.push_back(item);
                }
            }
            return result;
        }

        template <typename Comparator>
        vector<shared_ptr<T>> sortBy(Comparator comp) const {
            vector<shared_ptr<T>> sorted = items;
            sort(sorted.begin(), sorted.end(), comp);
            return sorted;
        }

        const vector<shared_ptr<T>>& getAll() const { return items; }
        vector<shared_ptr<T>>& getAllMutable() { return items; }

        bool isEmpty() const { return items.empty(); }
        size_t size() const { return items.size(); }
        void clear() { items.clear(); }

        int getNextId() const {
            int maxId = 0;
            for (const auto& item : items) {
                if (item && item->getId() > maxId) {
                    maxId = item->getId();
                }
            }
            return maxId + 1;
        }

        const string& getFileName() const { return fileName; }
        void setFileName(const string& fn) { fileName = fn; }

        virtual void saveToFile() = 0;
        virtual void loadFromFile() = 0;
    };

    // Шаблонные функции сортировки и фильтрации (паттерн Стратегия)
    template <typename T, typename Comparator>
    vector<shared_ptr<T>> sortItems(vector<shared_ptr<T>> list, Comparator comp) {
        sort(list.begin(), list.end(), comp);
        return list;
    }

    template <typename T, typename Predicate>
    vector<shared_ptr<T>> filterItems(const vector<shared_ptr<T>>& list, Predicate pred) {
        vector<shared_ptr<T>> result;
        for (const auto& item : list) {
            if (item && pred(item)) {
                result.push_back(item);
            }
        }
        return result;
    }

    // Репозиторий поставок
    class BatchRepository : public Repository<Batch> {
    private:
        ProductManager* productManager;
        SupplierManager* supplierManager;

    public:
        explicit BatchRepository(const string& fileName = "batches.txt",
                                 ProductManager* pm = nullptr,
                                 SupplierManager* sm = nullptr);

        void setManagers(ProductManager* pm, SupplierManager* sm);

        void saveToFile() override;
        void loadFromFile() override;

        vector<shared_ptr<Batch>> findByProductName(const string& name) const;
        vector<shared_ptr<Batch>> findBySupplierName(const string& name) const;
        vector<shared_ptr<Batch>> findByQuantityRange(int minQty, int maxQty) const;
        bool clearProductReference(int productId);
        bool clearSupplierReference(int supplierId);
        int getTotalQuantity() const;
    };

} // namespace WarehouseCore
