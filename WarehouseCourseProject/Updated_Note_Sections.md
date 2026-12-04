# Обновлённые разделы пояснительной записки

---

## РАЗДЕЛ 8. ОПИСАНИЕ АЛГОРИТМА ЗАПУСКА ПРИЛОЖЕНИЯ, ЕГО ИСПОЛЬЗОВАНИЯ, РЕЗУЛЬТАТЫ РАБОТЫ, ТЕСТИРОВАНИЯ ОБРАБОТКИ ОШИБОК

### Алгоритм запуска приложения

Разработанное консольное приложение «Автоматизированная система учёта и регистрации поступления товаров на склад логистической компании» предназначено для работы в операционной системе **Windows 10 / Windows 11** (а также совместимо с macOS 12 и выше при сборке компилятором с поддержкой стандарта C++17). Для работы с русскоязычным интерфейсом в консоли используется кодировка UTF-8 (`SetConsoleCP(65001)` и `SetConsoleOutputCP(65001)`), а корректное выравнивание таблиц обеспечивается встроенными функциями подсчёта кодовых точек UTF-8 (`utf8Length`, `padRightUtf8`, `padLeftUtf8`).

Запуск приложения возможен двумя способами:
1. **Без использования среды разработки (автономный запуск):** достаточно разместить исполняемый файл `WarehouseCourseProject.exe` в отдельной директории (например, `C:\Users\Кирилл\source\repos\WarehouseCourseProject\`) с правами на запись и запустить его двойным щелчком мыши или через командную строку Windows. При первом запуске программа автоматически создаёт файлы данных (`users.txt`, `products.txt`, `suppliers.txt`, `batches.txt`) и заполняет их начальным набором тестовых записей.
2. **Из интегрированной среды разработки Microsoft Visual Studio:** необходимо открыть файл решения `WarehouseCourseProject.sln`, выбрать конфигурацию `Release` или `Debug` (платформа `x64`, стандарт языка C++17, параметр компилятора `/utf-8`) и выполнить сборку и запуск (`Ctrl + F5` или `F5`).

После запуска на экран выводится главное меню авторизации (рисунок 8.1), в котором также отображается подсказка с тестовыми учётными записями для проверки работы системы.

![Рисунок 8.1 – Меню авторизации пользователей после запуска приложения](screenshots/8_1_auth_menu.png)
*Рисунок 8.1 – Меню авторизации пользователей после запуска приложения*

---

### Руководство пользователя

Для получения доступа к системе новый сотрудник может пройти процедуру регистрации (пункт `1` меню авторизации), указав логин, пароль, имя и фамилию (рисунок 8.2). Логин проверяется на уникальность, пароль хэшируется с использованием алгоритма FNV-1a с солью (`PasswordHasher::hashPassword`), а созданная учётная запись получает статус «Ожидает» до подтверждения администратором.

![Рисунок 8.2 – Регистрация нового пользователя](screenshots/8_2_registration.png)
*Рисунок 8.2 – Регистрация нового пользователя*

После подтверждения заявки администратором (или при входе под существующей активной учётной записью `ivanov` / `user123` или `admin` / `admin123`) пользователь выбирает пункт `2` («Вход в аккаунт»). В случае успешной проверки логина, хэша пароля и статуса активности открывается главное меню работы со складом (рисунок 8.3). Для обычного пользователя (`UserRole::User`) доступны только просмотр, поиск, сортировка, фильтрация данных и формирование отчёта.

![Рисунок 8.3 – Вход в систему и главное меню обычного пользователя](screenshots/8_3_user_login_menu.png)
*Рисунок 8.3 – Вход в систему и главное меню обычного пользователя*

При выборе раздела `1` («Работа с товарами») пользователь может просмотреть весь перечень товаров (рисунок 8.4), выполнить поиск по ID или фрагменту наименования (без учёта регистра, включая кириллицу), отсортировать список по ID или по алфавиту, а также отфильтровать по единице измерения (`шт.`, `кг`, `м`, `л`).

![Рисунок 8.4 – Меню работы с товарами и вывод списка товаров](screenshots/8_4_products_table.png)
*Рисунок 8.4 – Меню работы с товарами и вывод списка товаров*

Аналогично устроена работа с поставщиками (раздел `2`) и поставками/партиями товаров (раздел `3`). Таблица поставок объединяет данные о товаре, поставщике, количестве, единице измерения и дате поступления (рисунок 8.5).

![Рисунок 8.5 – Меню работы с поставками и вывод таблицы поставок](screenshots/8_5_batches_table.png)
*Рисунок 8.5 – Меню работы с поставками и вывод таблицы поставок*

Для реализации заказа и получения сводной информации по складу предназначен пункт `4` («Реализация заказа (формирование отчёта)»). Система агрегирует количество по каждому товару из всех зарегистрированных поставок, выводит итоговую таблицу и предлагает сохранить заказ-накладную в текстовый файл `report_order.txt` (рисунок 8.6).

![Рисунок 8.6 – Формирование отчёта по поступлению и остаткам товаров](screenshots/8_6_order_report.png)
*Рисунок 8.6 – Формирование отчёта по поступлению и остаткам товаров*

При входе с правами администратора (`admin` / `admin123`) в главном меню открываются дополнительные разделы: `5` («Управление пользователями») и `6` («Журнал операций (аудит)»), а в разделах товаров, поставщиков и поставок становятся доступны операции добавления, редактирования и удаления записей (пункты `5`–`7`). На рисунке 8.7 показан расширенный интерфейс администратора и таблица пользователей системы.

![Рисунок 8.7 – Расширенное меню администратора и управление пользователями](screenshots/8_7_admin_users.png)
*Рисунок 8.7 – Расширенное меню администратора и управление пользователями*

---

### Тестирование работы приложения и обработки ошибок

Для обеспечения надёжности и отказоустойчивости приложения в системе реализована собственная иерархия классов исключений (`WarehouseException` -> `FileException`, `AuthException`, `ValidationException`, `NotFoundException`) и набор функций строгой валидации ввода (`readInt`, `readNonEmptyString`, `readConfirmation`).

В ходе тестирования проверены следующие нештатные и ошибочные сценарии:
1. **Некорректный тип вводимых данных:** при вводе букв (`abc`) вместо номера пункта меню функция `readInt` перехватывает ошибку преобразования `stoi`, выводит сообщение «Ошибка: введите корректное целое число» и запрашивает повторный ввод без аварийного завершения программы (рисунок 8.8).
2. **Ошибка авторизации:** при попытке входа под несуществующим логином (`unknown`), с неверным паролем или под неподтверждённой учётной записью выбрасывается исключение `AuthException`, которое перехватывается в `Warehouse::run()` с выводом понятного сообщения (рисунок 8.8).
3. **Защита от дублирования логинов и пустых строк:** при регистрации уже существующего логина выбрасывается `ValidationException`; символы-разделители `|` автоматически очищаются функцией `sanitizeForFile()`, что предотвращает повреждение структуры текстовых файлов.
4. **Безопасное удаление записей:** перед удалением товара, поставщика, поставки или пользователя система проверяет непустоту списка, существование указанного ID и запрашивает явное подтверждение `(y/n)`.
5. **Безопасность хранения паролей:** в файле `users.txt` пароли не хранятся в открытом виде — вместо них записывается 64-битный хэш FNV-1a с солью (рисунок 8.9).

![Рисунок 8.8 – Тестирование обработки некорректного ввода и ошибки авторизации](screenshots/8_8_error_handling.png)
*Рисунок 8.8 – Тестирование обработки некорректного ввода и ошибки авторизации*

![Рисунок 8.9 – Хранение учётных данных и хэшей паролей в файле users.txt](screenshots/8_9_users_hashed.png)
*Рисунок 8.9 – Хранение учётных данных и хэшей паролей в файле users.txt*

Результаты тестирования подтвердили, что приложение устойчиво к ошибкам пользователя, корректно сохраняет и восстанавливает данные из текстовых файлов, ровно форматирует таблицы на русском языке в кодировке UTF-8 и полностью соответствует требованиям технического задания.

---

## ПРИЛОЖЕНИЕ А (обязательное). Листинг программы с комментариями

Ниже приведены ключевые фрагменты исходного кода основных модулей системы.

### Файл `Common.h` (фрагмент: исключения, UTF-8 выравнивание и валидация ввода)

```cpp
namespace WarehouseCore {

    // Собственная иерархия классов исключений
    class WarehouseException : public runtime_error {
    public:
        explicit WarehouseException(const string& msg) : runtime_error(msg) {}
    };

    class FileException : public WarehouseException {
    public:
        explicit FileException(const string& msg) : WarehouseException("Ошибка файла: " + msg) {}
    };

    class AuthException : public WarehouseException {
    public:
        explicit AuthException(const string& msg) : WarehouseException("Ошибка авторизации: " + msg) {}
    };

    class ValidationException : public WarehouseException {
    public:
        explicit ValidationException(const string& msg) : WarehouseException("Ошибка ввода: " + msg) {}
    };

    // Подсчёт реального количества символов (кодовых точек) в UTF-8 строке
    inline size_t utf8Length(const string& str) {
        size_t len = 0;
        for (unsigned char c : str) {
            if ((c & 0xC0) != 0x80) {
                ++len;
            }
        }
        return len;
    }

    // Выравнивание UTF-8 строки по левому краю для ровного вывода таблиц
    inline string padRightUtf8(const string& str, size_t width) {
        string truncated = utf8Truncate(str, width);
        size_t len = utf8Length(truncated);
        if (len >= width) return truncated;
        return truncated + string(width - len, ' ');
    }

    // Безопасный ввод целого числа в заданном диапазоне
    inline int readInt(const string& prompt, int minVal, int maxVal) {
        while (true) {
            cout << prompt;
            string line;
            if (!getline(cin, line)) {
                cin.clear();
                throw ValidationException("Поток ввода закрыт или повреждён.");
            }
            line = trim(line);
            if (line.empty()) {
                cout << "Ошибка: ввод не должен быть пустым. Повторите попытку.\n";
                continue;
            }
            try {
                size_t pos = 0;
                int value = stoi(line, &pos);
                if (pos != line.size()) {
                    cout << "Ошибка: введите целое число без лишних символов.\n";
                    continue;
                }
                if (value < minVal || value > maxVal) {
                    cout << "Ошибка: число должно быть от " << minVal << " до " << maxVal << ".\n";
                    continue;
                }
                return value;
            }
            catch (const exception&) {
                cout << "Ошибка: введите корректное целое число.\n";
            }
        }
    }
}
```

### Файл `Entities.h` (фрагмент: 3 уровня наследования и абстрактный класс)

```cpp
// Уровень 1: Абстрактный базовый класс
class Entity {
protected:
    int id;
    static int totalEntitiesCreated;
public:
    explicit Entity(int id = 0);
    virtual ~Entity() = default;

    inline int getId() const { return id; }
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
    inline const string& getName() const { return name; }
    inline void setName(const string& newName) { name = newName; }
};

// Уровень 3: Товар (наследуется от NamedEntity -> Entity)
class Product : public NamedEntity {
private:
    Unit unit;
public:
    Product(int id = 0, const string& name = "", Unit unit = Unit::Pieces);
    void print() const override;
    string toFileString() const override;
    string getEntityType() const override { return "Product"; }

    bool operator==(const Product& other) const;
    bool operator<(const Product& other) const;
    friend ostream& operator<<(ostream& os, const Product& p);
    friend istream& operator>>(istream& is, Product& p);
};
```

### Файл `Repository.h` (фрагмент: шаблонный абстрактный репозиторий и алгоритмы)

```cpp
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
        if (!item) throw ValidationException("Невозможно добавить пустой элемент.");
        items.push_back(item);
    }

    virtual bool removeItem(int id) {
        auto it = remove_if(items.begin(), items.end(),
            [id](const shared_ptr<T>& item) { return item && item->getId() == id; });
        if (it == items.end()) return false;
        items.erase(it, items.end());
        return true;
    }

    virtual void saveToFile() = 0;
    virtual void loadFromFile() = 0;
};

// Шаблонные функции сортировки и фильтрации (паттерн Стратегия)
template <typename T, typename Comparator>
vector<shared_ptr<T>> sortItems(vector<shared_ptr<T>> list, Comparator comp) {
    sort(list.begin(), list.end(), comp);
    return list;
}
```

### Файл `Warehouse.cpp` (фрагмент: главный цикл, удаление товара и отчёт)

```cpp
// Главный цикл программы (паттерн Одиночка + Фасад)
void Warehouse::run() {
    loadAllData();
    bool running = true;
    while (running) {
        try {
            cout << "\nМеню авторизации:\n"
                 << "  1. Регистрация нового пользователя\n"
                 << "  2. Вход в аккаунт\n"
                 << "  0. Выход из программы\n";
            int choice = readInt("Номер операции: ", 0, 2);
            switch (choice) {
            case 1: handleRegistration(); pauseConsole(); clearConsole(); break;
            case 2:
                handleLogin();
                if (authService.isLoggedIn()) warehouseMenu();
                else { cout << "Вход не выполнен.\n"; pauseConsole(); }
                clearConsole();
                break;
            case 0:
                saveAllData();
                running = false;
                break;
            }
        }
        catch (const WarehouseException& ex) {
            cout << "\n[!] " << ex.what() << "\n";
            if (cin.eof()) break;
            pauseConsole();
            clearConsole();
        }
    }
}

// Удаление товара (строго по блок-схеме Г.3)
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
    if (readConfirmation("Вы действительно хотите удалить этот товар? (y/n): ")) {
        productManager.removeProduct(id);
        productManager.saveToFile();
        auditLog->addEntry("Удалён товар ID=" + to_string(id));
        cout << "Товар успешно удалён из списка!\n";
    } else {
        cout << "Отменено.\n";
    }
}
```

### Файл `main.cpp` (точка входа и настройка UTF-8)

```cpp
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

#include "Warehouse.h"

using namespace std;
using namespace WarehouseCore;

int main() {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif
    try {
        Warehouse::getInstance().run();
    }
    catch (const exception& ex) {
        cerr << "Непредвиденная ошибка приложения: " << ex.what() << endl;
        return 1;
    }
    return 0;
}
```
