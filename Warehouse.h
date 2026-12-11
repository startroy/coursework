#pragma once

#include "AuthService.h"
#include "Managers.h"
#include "Repository.h"
#include <memory>

namespace WarehouseCore {

    // Паттерн Одиночка (Singleton) и Фасад (Facade)
    class Warehouse {
    private:
        BatchRepository batchRepository;
        AuthService authService;
        ProductManager productManager;
        SupplierManager supplierManager;
        unique_ptr<AuditLog> auditLog;

        Warehouse();
        Warehouse(const Warehouse&) = delete;
        Warehouse& operator=(const Warehouse&) = delete;

        // Шаблонный метод вывода таблицы для любой сущности
        template <typename T>
        void printEntityTable(const vector<shared_ptr<T>>& items,
                              const string& headerLine,
                              size_t width,
                              const string& emptyMessage) const {
            if (items.empty()) {
                cout << emptyMessage << "\n";
                return;
            }
            printLine(width, '=');
            cout << headerLine << "\n";
            printLine(width, '-');
            for (const auto& item : items) {
                if (item) {
                    item->print();
                }
            }
            printLine(width, '=');
            cout << "Всего записей: " << items.size() << "\n";
        }

        // Вспомогательные меню
        void handleRegistration();
        void handleLogin();
        void warehouseMenu();

        // Раздел «Товары» (по блок-схемам)
        void productsMenu();
        void showProducts(const vector<shared_ptr<Product>>& list) const;
        void searchProducts();
        void sortProducts();
        void filterProducts();
        void addProductMenu();
        void removeProductMenu();
        void editProductMenu();

        // Раздел «Поставщики»
        void suppliersMenu();
        void showSuppliers(const vector<shared_ptr<Supplier>>& list) const;
        void searchSuppliers();
        void sortSuppliers();
        void addSupplierMenu();
        void removeSupplierMenu();
        void editSupplierMenu();

        // Раздел «Поставки»
        void batchesMenu();
        void showBatches(const vector<shared_ptr<Batch>>& list) const;
        void searchBatches();
        void sortBatches();
        void filterBatches();
        void addBatchMenu();
        void removeBatchMenu();
        void editBatchMenu();

        // Раздел «Реализация заказа / Отчёт»
        void generateOrderReport();

        // Раздел «Аудит и полиморфная статистика» (только администратор)
        void showAuditAndStats() const;

        // Раздел «Пользователи» (только администратор)
        void usersMenu();
        void showUsers() const;
        void approveUserMenu();
        void addUserByAdminMenu();
        void editUserMenu();
        void removeUserMenu();

    public:
        static Warehouse& getInstance();

        void run();
        void initializeTestData();
        void saveAllData();
        void loadAllData();
    };

} // namespace WarehouseCore
