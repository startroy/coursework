#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <limits>
#include <cctype>
#include <algorithm>
#include <functional>

using namespace std;

namespace WarehouseCore {

    // ==================== Перечисления ====================

    enum class Unit {
        Pieces = 0,
        Kilograms = 1,
        Meters = 2,
        Liters = 3
    };

    enum class UserRole {
        User = 0,
        Admin = 1
    };

    inline string unitToString(Unit u) {
        switch (u) {
        case Unit::Pieces:    return "шт.";
        case Unit::Kilograms: return "кг";
        case Unit::Meters:    return "м";
        case Unit::Liters:    return "л";
        default:              return "шт.";
        }
    }

    inline Unit intToUnit(int val) {
        if (val < 0 || val > 3) return Unit::Pieces;
        return static_cast<Unit>(val);
    }

    inline string roleToString(UserRole r) {
        return (r == UserRole::Admin) ? "Администратор" : "Пользователь";
    }

    // ==================== Собственные классы исключений ====================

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

    class NotFoundException : public WarehouseException {
    public:
        explicit NotFoundException(const string& msg) : WarehouseException("Не найдено: " + msg) {}
    };

    // ==================== Хэширование паролей ====================

    class PasswordHasher {
    public:
        static string hashPassword(const string& password);
        static bool verifyPassword(const string& password, const string& hash);
    };

    // ==================== Динамическое выделение памяти (RAII-журнал) ====================

    class AuditLog {
    private:
        string* entries;
        size_t capacity;
        size_t count;

        void resize(size_t newCapacity);

    public:
        explicit AuditLog(size_t initialCapacity = 8);
        AuditLog(const AuditLog& other);
        AuditLog& operator=(const AuditLog& other);
        ~AuditLog();

        void addEntry(const string& entry);
        void printAll() const;
        size_t getCount() const { return count; }
    };

    // ==================== Работа с UTF-8 и выравнивание таблиц ====================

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

    // Безопасная обрезка UTF-8 строки до maxChars символов (без разрыва многобайтовых символов)
    inline string utf8Truncate(const string& str, size_t maxChars) {
        if (utf8Length(str) <= maxChars) return str;
        if (maxChars <= 3) {
            string res;
            size_t chars = 0;
            for (size_t i = 0; i < str.size(); ++i) {
                unsigned char c = static_cast<unsigned char>(str[i]);
                if ((c & 0xC0) != 0x80) {
                    if (chars >= maxChars) break;
                    ++chars;
                }
                res += str[i];
            }
            return res;
        }
        size_t limit = maxChars - 3;
        string res;
        size_t chars = 0;
        for (size_t i = 0; i < str.size(); ++i) {
            unsigned char c = static_cast<unsigned char>(str[i]);
            if ((c & 0xC0) != 0x80) {
                if (chars >= limit) break;
                ++chars;
            }
            res += str[i];
        }
        return res + "...";
    }

    // Выравнивание UTF-8 строки по левому краю до заданной ширины в символах
    inline string padRightUtf8(const string& str, size_t width) {
        string truncated = utf8Truncate(str, width);
        size_t len = utf8Length(truncated);
        if (len >= width) return truncated;
        return truncated + string(width - len, ' ');
    }

    // Выравнивание UTF-8 строки по правому краю до заданной ширины в символах
    inline string padLeftUtf8(const string& str, size_t width) {
        string truncated = utf8Truncate(str, width);
        size_t len = utf8Length(truncated);
        if (len >= width) return truncated;
        return string(width - len, ' ') + truncated;
    }

    inline void printLine(size_t totalWidth, char ch = '-') {
        cout << string(totalWidth, ch) << "\n";
    }

    // ==================== Безопасный ввод и валидация ====================

    inline string trim(const string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == string::npos) return "";
        size_t end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }

    inline string sanitizeForFile(const string& s) {
        string res = s;
        for (char& c : res) {
            if (c == '|' || c == '\n' || c == '\r') c = ' ';
        }
        return trim(res);
    }

    inline int readInt(const string& prompt, int minVal, int maxVal) {
        while (true) {
            cout << prompt;
            string line;
            if (!getline(cin, line)) {
                if (cin.eof()) {
                    throw ValidationException("Поток ввода закрыт (EOF).");
                }
                cin.clear();
                throw ValidationException("Поток ввода повреждён.");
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
            catch (const out_of_range&) {
                cout << "Ошибка: число выходит за допустимые пределы.\n";
            }
            catch (const invalid_argument&) {
                cout << "Ошибка: введите корректное целое число.\n";
            }
        }
    }

    inline string readNonEmptyString(const string& prompt, size_t maxChars = 60) {
        while (true) {
            cout << prompt;
            string line;
            if (!getline(cin, line)) {
                if (cin.eof()) {
                    throw ValidationException("Поток ввода закрыт (EOF).");
                }
                cin.clear();
                throw ValidationException("Поток ввода повреждён.");
            }
            line = sanitizeForFile(line);
            if (line.empty()) {
                cout << "Ошибка: строка не может быть пустой. Повторите попытку.\n";
                continue;
            }
            if (utf8Length(line) > maxChars) {
                cout << "Ошибка: длина текста не должна превышать " << maxChars << " символов.\n";
                continue;
            }
            return line;
        }
    }

    inline bool readConfirmation(const string& prompt) {
        while (true) {
            cout << prompt;
            string line;
            if (!getline(cin, line)) {
                if (!cin.eof()) {
                    cin.clear();
                }
                return false;
            }
            line = trim(line);
            if (line == "y" || line == "Y" || line == "д" || line == "Д") return true;
            if (line == "n" || line == "N" || line == "н" || line == "Н") return false;
            cout << "Ошибка: введите 'y' (да) или 'n' (нет).\n";
        }
    }

    inline void clearConsole() {
#ifdef _WIN32
        system("cls");
#else
        system("clear");
#endif
    }

    inline void pauseConsole() {
        if (cin.eof()) return;
        cout << "\nНажмите Enter для продолжения...";
        string dummy;
        getline(cin, dummy);
    }

    // Приведение UTF-8 строки (ASCII + кириллица) к нижнему регистру для поиска
    inline string toLowerUtf8(const string& str) {
        string res = str;
        for (size_t i = 0; i < res.size(); ++i) {
            unsigned char c = static_cast<unsigned char>(res[i]);
            if (c >= 'A' && c <= 'Z') {
                res[i] = static_cast<char>(c + 32);
            }
            else if (c == 0xD0 && i + 1 < res.size()) {
                unsigned char next = static_cast<unsigned char>(res[i + 1]);
                if (next >= 0x90 && next <= 0x9F) { // А..П -> а..п
                    res[i + 1] = static_cast<char>(next + 0x20);
                }
                else if (next >= 0xA0 && next <= 0xAF) { // Р..Я -> р..я
                    res[i] = static_cast<char>(0xD1);
                    res[i + 1] = static_cast<char>(next - 0x20);
                }
                else if (next == 0x81) { // Ё -> ё
                    res[i] = static_cast<char>(0xD1);
                    res[i + 1] = static_cast<char>(0x91);
                }
                ++i;
            }
        }
        return res;
    }

} // namespace WarehouseCore
