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
