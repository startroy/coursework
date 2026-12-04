#include "Warehouse.h"
#include <fstream>
#include <map>

namespace WarehouseCore {

    Warehouse::Warehouse()
        : batchRepository("batches.txt"),
          authService("users.txt"),
          productManager("products.txt"),
          supplierManager("suppliers.txt"),
          auditLog(make_unique<AuditLog>(16)) {
        batchRepository.setManagers(&productManager, &supplierManager);
    }

    Warehouse& Warehouse::getInstance() {
        static Warehouse instance;
        return instance;
    }

    void Warehouse::initializeTestData() {
        if (authService.isEmpty()) {
            authService.registerUser("admin", "admin123", "Ярослав", "Администраторов", UserRole::Admin, true);
            authService.registerUser("ivanov", "user123", "Иван", "Иванов", UserRole::User, true);
            authService.registerUser("petrov", "user123", "Пётр", "Петров", UserRole::User, false);
        }

        if (productManager.isEmpty()) {
            productManager.addProduct("Ноутбук Lenovo ThinkPad", Unit::Pieces);
            productManager.addProduct("Монитор Dell 27\"", Unit::Pieces);
            productManager.addProduct("Кабель HDMI 2.0", Unit::Meters);
            productManager.addProduct("Масло моторное 5W-40", Unit::Liters);
            productManager.addProduct("Бумага А4 SvetoCopy", Unit::Kilograms);
            productManager.addProduct("Клавиатура Logitech K120", Unit::Pieces);
            productManager.addProduct("Антифриз G12+", Unit::Liters);
        }

        if (supplierManager.isEmpty()) {
            supplierManager.addSupplier("ООО «ТехноПоставка»");
            supplierManager.addSupplier("ЗАО «БелЛогистик»");
            supplierManager.addSupplier("ИП Смирнов А.В.");
            supplierManager.addSupplier("ООО «ОфисТрейд»");
        }

        if (batchRepository.isEmpty()) {
            batchRepository.addItem(make_shared<Batch>(1, productManager.getProductById(1), supplierManager.getSupplierById(1), 15, "01.12.2026"));
            batchRepository.addItem(make_shared<Batch>(2, productManager.getProductById(2), supplierManager.getSupplierById(1), 24, "01.12.2026"));
            batchRepository.addItem(make_shared<Batch>(3, productManager.getProductById(3), supplierManager.getSupplierById(2), 150, "02.12.2026"));
            batchRepository.addItem(make_shared<Batch>(4, productManager.getProductById(4), supplierManager.getSupplierById(3), 80, "02.12.2026"));
            batchRepository.addItem(make_shared<Batch>(5, productManager.getProductById(5), supplierManager.getSupplierById(4), 200, "03.12.2026"));
            batchRepository.addItem(make_shared<Batch>(6, productManager.getProductById(6), supplierManager.getSupplierById(1), 40, "04.12.2026"));
        }

        saveAllData();
        auditLog->addEntry("Инициализированы начальные тестовые данные.");
    }

    void Warehouse::saveAllData() {
        authService.saveToFile();
        productManager.saveToFile();
        supplierManager.saveToFile();
        batchRepository.saveToFile();
    }

    void Warehouse::loadAllData() {
        authService.loadFromFile();
        productManager.loadFromFile();
        supplierManager.loadFromFile();
        batchRepository.loadFromFile();

        if (authService.isEmpty() || productManager.isEmpty() ||
            supplierManager.isEmpty() || batchRepository.isEmpty()) {
            initializeTestData();
        }
        else {
            auditLog->addEntry("Данные успешно загружены из файлов.");
        }
    }

    // ==================== Главный цикл (Блок-схема 1) ====================

    void Warehouse::run() {
        loadAllData();
        bool running = true;

        while (running) {
            try {
                cout << "\n======================================================\n";
                cout << "  СИСТЕМА УЧЁТА И РЕГИСТРАЦИИ ПОСТУПЛЕНИЯ ТОВАРОВ\n";
                cout << "======================================================\n";
                cout << "Меню авторизации:\n";
                cout << "  1. Регистрация нового пользователя\n";
                cout << "  2. Вход в аккаунт\n";
                cout << "  0. Выход из программы\n";
                cout << "------------------------------------------------------\n";
                cout << "Подсказка (тестовые аккаунты): admin/admin123 | ivanov/user123\n";

                int choice = readInt("Номер операции: ", 0, 2);

                switch (choice) {
                case 1:
                    handleRegistration();
                    pauseConsole();
                    clearConsole();
                    break;
                case 2:
                    handleLogin();
                    if (authService.isLoggedIn()) {
                        warehouseMenu();
                    }
                    else {
                        cout << "Вход не выполнен.\n";
                        pauseConsole();
                    }
                    clearConsole();
                    break;
                case 0:
                    saveAllData();
                    cout << "Выход из программы. Все данные сохранены.\n";
                    running = false;
                    break;
                }
            }
            catch (const WarehouseException& ex) {
                cout << "\n[!] " << ex.what() << "\n";
                auditLog->addEntry(string("Исключение: ") + ex.what());
                if (cin.eof()) {
                    running = false;
                    break;
                }
                pauseConsole();
                clearConsole();
            }
            catch (const exception& ex) {
                cout << "\n[!] Критическая ошибка: " << ex.what() << "\n";
                pauseConsole();
                clearConsole();
            }
        }
    }

    void Warehouse::handleRegistration() {
        cout << "\n--- Регистрация нового пользователя ---\n";
        string username = readNonEmptyString("Логин: ", 20);
        string password = readNonEmptyString("Пароль: ", 30);
        string firstName = readNonEmptyString("Имя: ", 25);
        string lastName = readNonEmptyString("Фамилия: ", 25);

        authService.registerUser(username, password, firstName, lastName, UserRole::User, false);
        authService.saveToFile();
        auditLog->addEntry("Зарегистрирован новый пользователь (ожидает подтверждения): " + username);
        cout << "Регистрация выполнена! Ожидайте подтверждения администратором.\n";
    }

    void Warehouse::handleLogin() {
        cout << "\n--- Вход в аккаунт ---\n";
        string username = readNonEmptyString("Логин: ", 20);
        string password = readNonEmptyString("Пароль: ", 30);

        if (authService.login(username, password)) {
            auto u = authService.getCurrentUser();
            auditLog->addEntry("Вход в систему: " + u->getUsername() + " (" + roleToString(u->getRole()) + ")");
            cout << "Добро пожаловать, " << u->getFullName()
                 << " [" << roleToString(u->getRole()) << "]!\n";
        }
    }

    // ==================== Работа со складом ====================

    void Warehouse::warehouseMenu() {
        bool inWarehouse = true;
        while (inWarehouse && authService.isLoggedIn()) {
            try {
                auto u = authService.getCurrentUser();
                cout << "\n======================================================\n";
                cout << "  РАБОТА СО СКЛАДОМ | Пользователь: " << u->getFullName()
                     << " (" << roleToString(u->getRole()) << ")\n";
                cout << "======================================================\n";
                cout << "  1. Работа с товарами\n";
                cout << "  2. Работа с поставщиками\n";
                cout << "  3. Работа с поставками\n";
                cout << "  4. Реализация заказа (формирование отчёта)\n";
                if (authService.isAdmin()) {
                    cout << "  5. Управление пользователями\n";
                    cout << "  6. Журнал операций (аудит)\n";
                }
                cout << "  0. Выйти из аккаунта\n";

                int maxChoice = authService.isAdmin() ? 6 : 4;
                int choice = readInt("Выберите раздел: ", 0, maxChoice);

                switch (choice) {
                case 1:
                    productsMenu();
                    break;
                case 2:
                    suppliersMenu();
                    break;
                case 3:
                    batchesMenu();
                    break;
                case 4:
                    generateOrderReport();
                    pauseConsole();
                    break;
                case 5:
                    if (authService.isAdmin()) usersMenu();
                    break;
                case 6:
                    if (authService.isAdmin()) {
                        auditLog->printAll();
                        pauseConsole();
                    }
                    break;
                case 0:
                    auditLog->addEntry("Выход из аккаунта: " + u->getUsername());
                    authService.logout();
                    inWarehouse = false;
                    break;
                }
            }
            catch (const WarehouseException& ex) {
                cout << "\n[!] " << ex.what() << "\n";
                if (cin.eof()) {
                    inWarehouse = false;
                    break;
                }
                pauseConsole();
            }
        }
    }

    // ==================== Работа с товарами (Блок-схемы 2 и 3) ====================

    void Warehouse::productsMenu() {
        bool active = true;
        while (active) {
            cout << "\n--- Работа с товарами ---\n";
            cout << "  1. Показать все товары\n";
            cout << "  2. Искать товары\n";
            cout << "  3. Отсортировать товары\n";
            cout << "  4. Отфильтровать товары\n";
            if (authService.isAdmin()) {
                cout << "  5. Добавить товар\n";
                cout << "  6. Удалить товар\n";
                cout << "  7. Редактировать товар\n";
            }
            cout << "  0. Назад\n";

            int maxOpt = authService.isAdmin() ? 7 : 4;
            int choice = readInt("Номер функции: ", 0, maxOpt);

            switch (choice) {
            case 0:
                cout << "Отменено.\n";
                active = false;
                break;
            case 1:
                showProducts(productManager.getAll());
                pauseConsole();
                break;
            case 2:
                searchProducts();
                pauseConsole();
                break;
            case 3:
                sortProducts();
                pauseConsole();
                break;
            case 4:
                filterProducts();
                pauseConsole();
                break;
            case 5:
                if (authService.isAdmin()) addProductMenu();
                pauseConsole();
                break;
            case 6:
                if (authService.isAdmin()) removeProductMenu();
                pauseConsole();
                break;
            case 7:
                if (authService.isAdmin()) editProductMenu();
                pauseConsole();
                break;
            }
        }
    }

    void Warehouse::showProducts(const vector<shared_ptr<Product>>& list) const {
        string header = "| " + padLeftUtf8("ID", 4)
                      + " | " + padRightUtf8("Наименование товара", 34)
                      + " | " + padRightUtf8("Ед. изм.", 8) + " |";
        printEntityTable(list, header, 56, "Список товаров пуст.");
    }

    void Warehouse::searchProducts() {
        if (productManager.isEmpty()) {
            cout << "Список товаров пуст.\n";
            return;
        }
        cout << "\nПоиск товаров:\n  1. По ID\n  2. По наименованию\n";
        int mode = readInt("Выберите способ поиска: ", 1, 2);
        if (mode == 1) {
            int id = readInt("Введите ID товара: ", 1, 1000000);
            auto p = productManager.getProductById(id);
            if (!p) {
                cout << "Товар с ID " << id << " не найден.\n";
            }
            else {
                showProducts({ p });
            }
        }
        else {
            string q = readNonEmptyString("Введите часть наименования: ", 40);
            auto found = productManager.findByName(q);
            showProducts(found);
        }
    }

    void Warehouse::sortProducts() {
        if (productManager.isEmpty()) {
            cout << "Список товаров пуст.\n";
            return;
        }
        cout << "\nСортировка товаров:\n  1. По ID (по возрастанию)\n  2. По ID (по убыванию)\n  3. По алфавиту (А-Я)\n  4. По алфавиту (Я-А)\n";
        int mode = readInt("Выберите тип сортировки: ", 1, 4);
        vector<shared_ptr<Product>> sorted;
        if (mode == 1) sorted = productManager.getSortedById(true);
        else if (mode == 2) sorted = productManager.getSortedById(false);
        else if (mode == 3) sorted = productManager.getSortedByName(true);
        else sorted = productManager.getSortedByName(false);
        showProducts(sorted);
    }

    void Warehouse::filterProducts() {
        if (productManager.isEmpty()) {
            cout << "Список товаров пуст.\n";
            return;
        }
        cout << "\nФильтр по единице измерения:\n  0. шт.\n  1. кг\n  2. м\n  3. л\n";
        int u = readInt("Выберите единицу измерения: ", 0, 3);
        auto filtered = productManager.filterByUnit(intToUnit(u));
        showProducts(filtered);
    }

    void Warehouse::addProductMenu() {
        cout << "\n--- Добавление товара ---\n";
        string name = readNonEmptyString("Наименование товара: ", 40);
        cout << "Единица измерения (0 - шт., 1 - кг, 2 - м, 3 - л):\n";
        int u = readInt("Выбор: ", 0, 3);
        auto p = productManager.addProduct(name, intToUnit(u));
        productManager.saveToFile();
        auditLog->addEntry("Добавлен товар ID=" + to_string(p->getId()) + " (" + p->getName() + ")");
        cout << "Товар успешно добавлен! ID: " << p->getId() << "\n";
    }

    // Блок-схема 3: Удаление товара
    void Warehouse::removeProductMenu() {
        if (productManager.isEmpty()) {
            cout << "Список товаров пуст.\n";
            return;
        }
        showProducts(productManager.getAll());
        int id = readInt("Введите id товара для удаления: ", 1, 1000000);
        auto p = productManager.getProductById(id);
        if (!p) {
            cout << "Такого товара не найдено.\n";
            return;
        }
        cout << "Выбран товар: " << p->getName() << "\n";
        if (readConfirmation("Вы действительно хотите удалить этот товар? (y/n): ")) {
            productManager.removeProduct(id);
            productManager.saveToFile();
            auditLog->addEntry("Удалён товар ID=" + to_string(id));
            cout << "Товар успешно удалён из списка!\n";
        }
        else {
            cout << "Отменено.\n";
        }
    }

    void Warehouse::editProductMenu() {
        if (productManager.isEmpty()) {
            cout << "Список товаров пуст.\n";
            return;
        }
        showProducts(productManager.getAll());
        int id = readInt("Введите ID товара для редактирования: ", 1, 1000000);
        auto p = productManager.getProductById(id);
        if (!p) {
            cout << "Такого товара не найдено.\n";
            return;
        }
        string newName = readNonEmptyString("Новое наименование: ", 40);
        cout << "Новая единица измерения (0 - шт., 1 - кг, 2 - м, 3 - л):\n";
        int u = readInt("Выбор: ", 0, 3);
        p->setName(newName);
        p->setUnit(intToUnit(u));
        productManager.saveToFile();
        auditLog->addEntry("Отредактирован товар ID=" + to_string(id));
        cout << "Товар успешно обновлён!\n";
    }

    // ==================== Работа с поставщиками ====================

    void Warehouse::suppliersMenu() {
        bool active = true;
        while (active) {
            cout << "\n--- Работа с поставщиками ---\n";
            cout << "  1. Показать всех поставщиков\n";
            cout << "  2. Искать поставщиков\n";
            cout << "  3. Отсортировать поставщиков\n";
            if (authService.isAdmin()) {
                cout << "  4. Добавить поставщика\n";
                cout << "  5. Удалить поставщика\n";
                cout << "  6. Редактировать поставщика\n";
            }
            cout << "  0. Назад\n";

            int maxOpt = authService.isAdmin() ? 6 : 3;
            int choice = readInt("Номер функции: ", 0, maxOpt);

            switch (choice) {
            case 0: active = false; break;
            case 1: showSuppliers(supplierManager.getAll()); pauseConsole(); break;
            case 2: searchSuppliers(); pauseConsole(); break;
            case 3: sortSuppliers(); pauseConsole(); break;
            case 4: if (authService.isAdmin()) addSupplierMenu(); pauseConsole(); break;
            case 5: if (authService.isAdmin()) removeSupplierMenu(); pauseConsole(); break;
            case 6: if (authService.isAdmin()) editSupplierMenu(); pauseConsole(); break;
            }
        }
    }

    void Warehouse::showSuppliers(const vector<shared_ptr<Supplier>>& list) const {
        string header = "| " + padLeftUtf8("ID", 4)
                      + " | " + padRightUtf8("Наименование поставщика", 42) + " |";
        printEntityTable(list, header, 53, "Список поставщиков пуст.");
    }

    void Warehouse::searchSuppliers() {
        if (supplierManager.isEmpty()) {
            cout << "Список поставщиков пуст.\n";
            return;
        }
        cout << "\nПоиск поставщиков:\n  1. По ID\n  2. По наименованию\n";
        int mode = readInt("Выберите способ: ", 1, 2);
        if (mode == 1) {
            int id = readInt("Введите ID поставщика: ", 1, 1000000);
            auto s = supplierManager.getSupplierById(id);
            if (!s) cout << "Поставщик не найден.\n";
            else showSuppliers({ s });
        }
        else {
            string q = readNonEmptyString("Введите часть наименования: ", 40);
            showSuppliers(supplierManager.findByName(q));
        }
    }

    void Warehouse::sortSuppliers() {
        if (supplierManager.isEmpty()) {
            cout << "Список поставщиков пуст.\n";
            return;
        }
        cout << "\nСортировка поставщиков:\n  1. По ID\n  2. По алфавиту (А-Я)\n";
        int mode = readInt("Выбор: ", 1, 2);
        showSuppliers(mode == 1 ? supplierManager.getSortedById(true)
                                : supplierManager.getSortedByName(true));
    }

    void Warehouse::addSupplierMenu() {
        string name = readNonEmptyString("Наименование поставщика: ", 45);
        auto s = supplierManager.addSupplier(name);
        supplierManager.saveToFile();
        auditLog->addEntry("Добавлен поставщик ID=" + to_string(s->getId()) + " (" + s->getName() + ")");
        cout << "Поставщик успешно добавлен! ID: " << s->getId() << "\n";
    }

    void Warehouse::removeSupplierMenu() {
        if (supplierManager.isEmpty()) {
            cout << "Список поставщиков пуст.\n";
            return;
        }
        showSuppliers(supplierManager.getAll());
        int id = readInt("Введите ID поставщика для удаления: ", 1, 1000000);
        auto s = supplierManager.getSupplierById(id);
        if (!s) {
            cout << "Поставщик не найден.\n";
            return;
        }
        if (readConfirmation("Удалить поставщика \"" + s->getName() + "\"? (y/n): ")) {
            supplierManager.removeSupplier(id);
            supplierManager.saveToFile();
            auditLog->addEntry("Удалён поставщик ID=" + to_string(id));
            cout << "Поставщик успешно удалён!\n";
        }
        else {
            cout << "Отменено.\n";
        }
    }

    void Warehouse::editSupplierMenu() {
        if (supplierManager.isEmpty()) {
            cout << "Список поставщиков пуст.\n";
            return;
        }
        showSuppliers(supplierManager.getAll());
        int id = readInt("Введите ID поставщика для редактирования: ", 1, 1000000);
        auto s = supplierManager.getSupplierById(id);
        if (!s) {
            cout << "Поставщик не найден.\n";
            return;
        }
        string newName = readNonEmptyString("Новое наименование: ", 45);
        s->setName(newName);
        supplierManager.saveToFile();
        auditLog->addEntry("Отредактирован поставщик ID=" + to_string(id));
        cout << "Данные поставщика обновлены!\n";
    }

    // ==================== Работа с поставками ====================

    void Warehouse::batchesMenu() {
        bool active = true;
        while (active) {
            cout << "\n--- Работа с поставками (партиями) ---\n";
            cout << "  1. Показать все поставки\n";
            cout << "  2. Искать поставки\n";
            cout << "  3. Отсортировать поставки\n";
            cout << "  4. Отфильтровать поставки по количеству\n";
            if (authService.isAdmin()) {
                cout << "  5. Зарегистрировать новую поставку\n";
                cout << "  6. Удалить поставку\n";
                cout << "  7. Редактировать количество в поставке\n";
            }
            cout << "  0. Назад\n";

            int maxOpt = authService.isAdmin() ? 7 : 4;
            int choice = readInt("Номер функции: ", 0, maxOpt);

            switch (choice) {
            case 0: active = false; break;
            case 1: showBatches(batchRepository.getAll()); pauseConsole(); break;
            case 2: searchBatches(); pauseConsole(); break;
            case 3: sortBatches(); pauseConsole(); break;
            case 4: filterBatches(); pauseConsole(); break;
            case 5: if (authService.isAdmin()) addBatchMenu(); pauseConsole(); break;
            case 6: if (authService.isAdmin()) removeBatchMenu(); pauseConsole(); break;
            case 7: if (authService.isAdmin()) editBatchMenu(); pauseConsole(); break;
            }
        }
    }

    void Warehouse::showBatches(const vector<shared_ptr<Batch>>& list) const {
        string header = "| " + padLeftUtf8("ID", 4)
                      + " | " + padRightUtf8("Товар", 24)
                      + " | " + padRightUtf8("Поставщик", 22)
                      + " | " + padLeftUtf8("Кол-во", 7)
                      + " | " + padRightUtf8("Ед.", 5)
                      + " | " + padRightUtf8("Дата", 10) + " |";
        printEntityTable(list, header, 89, "Список поставок пуст.");
    }

    void Warehouse::searchBatches() {
        if (batchRepository.isEmpty()) {
            cout << "Список поставок пуст.\n";
            return;
        }
        cout << "\nПоиск поставок:\n  1. По ID\n  2. По наименованию товара\n  3. По поставщику\n  4. По точному количеству\n";
        int mode = readInt("Выбор: ", 1, 4);
        if (mode == 1) {
            int id = readInt("Введите ID поставки: ", 1, 1000000);
            auto b = batchRepository.getItemById(id);
            if (!b) cout << "Поставка не найдена.\n";
            else showBatches({ b });
        }
        else if (mode == 2) {
            string q = readNonEmptyString("Наименование товара: ", 30);
            showBatches(batchRepository.findByProductName(q));
        }
        else if (mode == 3) {
            string q = readNonEmptyString("Наименование поставщика: ", 30);
            showBatches(batchRepository.findBySupplierName(q));
        }
        else {
            int qty = readInt("Точное количество: ", 1, 1000000);
            showBatches(batchRepository.findByQuantityRange(qty, qty));
        }
    }

    void Warehouse::sortBatches() {
        if (batchRepository.isEmpty()) {
            cout << "Список поставок пуст.\n";
            return;
        }
        cout << "\nСортировка поставок:\n  1. По ID\n  2. По количеству (возрастание)\n  3. По количеству (убывание)\n  4. По наименованию товара\n";
        int mode = readInt("Выбор: ", 1, 4);
        const auto& all = batchRepository.getAll();
        vector<shared_ptr<Batch>> sorted;
        if (mode == 1) {
            sorted = sortItems(all, [](const shared_ptr<Batch>& a, const shared_ptr<Batch>& b) {
                return a->getId() < b->getId();
            });
        }
        else if (mode == 2) {
            sorted = sortItems(all, [](const shared_ptr<Batch>& a, const shared_ptr<Batch>& b) {
                return *a < *b;
            });
        }
        else if (mode == 3) {
            sorted = sortItems(all, [](const shared_ptr<Batch>& a, const shared_ptr<Batch>& b) {
                return *b < *a;
            });
        }
        else {
            sorted = sortItems(all, [](const shared_ptr<Batch>& a, const shared_ptr<Batch>& b) {
                string na = a->getProduct() ? toLowerUtf8(a->getProduct()->getName()) : "";
                string nb = b->getProduct() ? toLowerUtf8(b->getProduct()->getName()) : "";
                return na < nb;
            });
        }
        showBatches(sorted);
    }

    void Warehouse::filterBatches() {
        if (batchRepository.isEmpty()) {
            cout << "Список поставок пуст.\n";
            return;
        }
        int minQ = readInt("Минимальное количество: ", 0, 1000000);
        int maxQ = readInt("Максимальное количество: ", minQ, 1000000);
        showBatches(batchRepository.findByQuantityRange(minQ, maxQ));
    }

    void Warehouse::addBatchMenu() {
        if (productManager.isEmpty() || supplierManager.isEmpty()) {
            cout << "Сначала добавьте хотя бы один товар и одного поставщика.\n";
            return;
        }
        showProducts(productManager.getAll());
        int prodId = readInt("Введите ID товара: ", 1, 1000000);
        auto prod = productManager.getProductById(prodId);
        if (!prod) {
            cout << "Товар с таким ID не найден.\n";
            return;
        }

        showSuppliers(supplierManager.getAll());
        int suppId = readInt("Введите ID поставщика: ", 1, 1000000);
        auto supp = supplierManager.getSupplierById(suppId);
        if (!supp) {
            cout << "Поставщик с таким ID не найден.\n";
            return;
        }

        int qty = readInt("Количество товара: ", 1, 1000000);
        string dateStr = readNonEmptyString("Дата поступления (например, 04.12.2026): ", 15);

        int newId = batchRepository.getNextId();
        batchRepository.addItem(make_shared<Batch>(newId, prod, supp, qty, dateStr));
        batchRepository.saveToFile();
        auditLog->addEntry("Зарегистрирована поставка ID=" + to_string(newId) + " (" + prod->getName() + ", " + to_string(qty) + ")");
        cout << "Поставка успешно зарегистрирована! ID: " << newId << "\n";
    }

    void Warehouse::removeBatchMenu() {
        if (batchRepository.isEmpty()) {
            cout << "Список поставок пуст.\n";
            return;
        }
        showBatches(batchRepository.getAll());
        int id = readInt("Введите ID поставки для удаления: ", 1, 1000000);
        if (!batchRepository.getItemById(id)) {
            cout << "Поставка не найдена.\n";
            return;
        }
        if (readConfirmation("Удалить поставку ID " + to_string(id) + "? (y/n): ")) {
            batchRepository.removeItem(id);
            batchRepository.saveToFile();
            auditLog->addEntry("Удалена поставка ID=" + to_string(id));
            cout << "Поставка удалена!\n";
        }
        else {
            cout << "Отменено.\n";
        }
    }

    void Warehouse::editBatchMenu() {
        if (batchRepository.isEmpty()) {
            cout << "Список поставок пуст.\n";
            return;
        }
        showBatches(batchRepository.getAll());
        int id = readInt("Введите ID поставки для редактирования: ", 1, 1000000);
        auto b = batchRepository.getItemById(id);
        if (!b) {
            cout << "Поставка не найдена.\n";
            return;
        }
        int qty = readInt("Новое количество: ", 1, 1000000);
        string dateStr = readNonEmptyString("Новая дата поступления: ", 15);
        b->setQuantity(qty);
        b->setArrivalDate(dateStr);
        batchRepository.saveToFile();
        auditLog->addEntry("Отредактирована поставка ID=" + to_string(id));
        cout << "Поставка обновлена!\n";
    }

    // ==================== Реализация заказа / Отчёт ====================

    void Warehouse::generateOrderReport() {
        cout << "\n==================================================================\n";
        cout << "        ОТЧЁТ ПО ПОСТУПЛЕНИЮ И ОСТАТКАМ ТОВАРОВ НА СКЛАДЕ\n";
        cout << "==================================================================\n";

        if (batchRepository.isEmpty()) {
            cout << "Нет данных о поставках для формирования отчёта.\n";
            return;
        }

        // Агрегация остатков по товарам
        map<int, int> totalsByProduct;
        for (const auto& b : batchRepository.getAll()) {
            if (b && b->getProduct()) {
                totalsByProduct[b->getProduct()->getId()] += b->getQuantity();
            }
        }

        cout << "| " << padLeftUtf8("ID", 4)
             << " | " << padRightUtf8("Наименование товара", 32)
             << " | " << padLeftUtf8("Всего", 8)
             << " | " << padRightUtf8("Ед. изм.", 8) << " |\n";
        printLine(65, '-');

        for (const auto& pair : totalsByProduct) {
            auto prod = productManager.getProductById(pair.first);
            if (!prod) continue;
            cout << "| " << padLeftUtf8(to_string(prod->getId()), 4)
                 << " | " << padRightUtf8(prod->getName(), 32)
                 << " | " << padLeftUtf8(to_string(pair.second), 8)
                 << " | " << padRightUtf8(unitToString(prod->getUnit()), 8) << " |\n";
        }
        printLine(65, '=');
        cout << "Итого поставок: " << batchRepository.size()
             << " | Суммарный объём единиц: " << batchRepository.getTotalQuantity() << "\n";

        if (readConfirmation("\nСохранить отчёт (заказ-накладную) в файл report_order.txt? (y/n): ")) {
            ofstream out("report_order.txt");
            if (!out.is_open()) {
                throw FileException("Не удалось создать файл отчёта report_order.txt.");
            }
            out << "ОТЧЁТ ПО ПОСТУПЛЕНИЮ ТОВАРОВ НА СКЛАД\n";
            out << "Сформировал: " << authService.getCurrentUser()->getFullName() << "\n";
            out << "-----------------------------------------------------------------\n";
            for (const auto& pair : totalsByProduct) {
                auto prod = productManager.getProductById(pair.first);
                if (!prod) continue;
                out << prod->getId() << ". " << prod->getName()
                    << " — " << pair.second << " " << unitToString(prod->getUnit()) << "\n";
            }
            out << "-----------------------------------------------------------------\n";
            out << "Всего поставок: " << batchRepository.size()
                << ", суммарное количество: " << batchRepository.getTotalQuantity() << "\n";
            out.close();
            auditLog->addEntry("Сформирован и сохранён отчёт report_order.txt");
            cout << "Отчёт успешно сохранён в файл report_order.txt!\n";
        }
    }

    // ==================== Управление пользователями (Администратор) ====================

    void Warehouse::usersMenu() {
        bool active = true;
        while (active) {
            cout << "\n--- Управление пользователями ---\n";
            cout << "  1. Показать всех пользователей\n";
            cout << "  2. Подтвердить регистрацию пользователя\n";
            cout << "  3. Добавить пользователя\n";
            cout << "  4. Изменить роль / данные пользователя\n";
            cout << "  5. Удалить пользователя\n";
            cout << "  0. Назад\n";

            int choice = readInt("Номер функции: ", 0, 5);
            switch (choice) {
            case 0: active = false; break;
            case 1: showUsers(); pauseConsole(); break;
            case 2: approveUserMenu(); pauseConsole(); break;
            case 3: addUserByAdminMenu(); pauseConsole(); break;
            case 4: editUserMenu(); pauseConsole(); break;
            case 5: removeUserMenu(); pauseConsole(); break;
            }
        }
    }

    void Warehouse::showUsers() const {
        string header = "| " + padLeftUtf8("ID", 4)
                      + " | " + padRightUtf8("Логин", 15)
                      + " | " + padRightUtf8("ФИО", 24)
                      + " | " + padRightUtf8("Роль", 14)
                      + " | " + padRightUtf8("Статус", 9) + " |";
        printEntityTable(authService.getAllUsers(), header, 82, "Список пользователей пуст.");
    }

    void Warehouse::approveUserMenu() {
        showUsers();
        int id = readInt("Введите ID пользователя для активации: ", 1, 1000000);
        if (authService.approveRegistration(id)) {
            authService.saveToFile();
            auditLog->addEntry("Активирован пользователь ID=" + to_string(id));
            cout << "Пользователь успешно активирован!\n";
        }
        else {
            cout << "Пользователь с таким ID не найден.\n";
        }
    }

    void Warehouse::addUserByAdminMenu() {
        string username = readNonEmptyString("Логин: ", 20);
        string password = readNonEmptyString("Пароль: ", 30);
        string firstName = readNonEmptyString("Имя: ", 25);
        string lastName = readNonEmptyString("Фамилия: ", 25);
        int roleInt = readInt("Роль (0 - Пользователь, 1 - Администратор): ", 0, 1);
        UserRole role = (roleInt == 1) ? UserRole::Admin : UserRole::User;
        authService.registerUser(username, password, firstName, lastName, role, true);
        authService.saveToFile();
        auditLog->addEntry("Администратором добавлен пользователь: " + username);
        cout << "Пользователь успешно добавлен!\n";
    }

    void Warehouse::editUserMenu() {
        showUsers();
        int id = readInt("Введите ID пользователя для редактирования: ", 1, 1000000);
        auto u = authService.getUserById(id);
        if (!u) {
            cout << "Пользователь не найден.\n";
            return;
        }
        string fn = readNonEmptyString("Новое имя: ", 25);
        string ln = readNonEmptyString("Новая фамилия: ", 25);
        int roleInt = readInt("Новая роль (0 - Пользователь, 1 - Администратор): ", 0, 1);
        u->setFirstName(fn);
        u->setLastName(ln);
        u->setRole(roleInt == 1 ? UserRole::Admin : UserRole::User);
        authService.saveToFile();
        auditLog->addEntry("Отредактирован пользователь ID=" + to_string(id));
        cout << "Данные пользователя обновлены!\n";
    }

    void Warehouse::removeUserMenu() {
        showUsers();
        int id = readInt("Введите ID пользователя для удаления: ", 1, 1000000);
        if (!authService.getUserById(id)) {
            cout << "Пользователь не найден.\n";
            return;
        }
        if (readConfirmation("Вы действительно хотите удалить пользователя ID " + to_string(id) + "? (y/n): ")) {
            if (authService.removeUser(id)) {
                authService.saveToFile();
                auditLog->addEntry("Удалён пользователь ID=" + to_string(id));
                cout << "Пользователь удалён!\n";
            }
        }
        else {
            cout << "Отменено.\n";
        }
    }

} // namespace WarehouseCore
