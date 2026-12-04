#include "Repository.h"
#include "Managers.h"
#include <fstream>
#include <sstream>

namespace WarehouseCore {

    BatchRepository::BatchRepository(const string& fileName,
                                     ProductManager* pm,
                                     SupplierManager* sm)
        : Repository<Batch>(fileName), productManager(pm), supplierManager(sm) {}

    void BatchRepository::setManagers(ProductManager* pm, SupplierManager* sm) {
        productManager = pm;
        supplierManager = sm;
    }

    void BatchRepository::saveToFile() {
        ofstream out(fileName);
        if (!out.is_open()) {
            throw FileException("Не удалось открыть файл для записи: " + fileName);
        }
        for (const auto& b : items) {
            if (b) {
                out << *b << "\n";
                if (out.bad()) {
                    throw FileException("Ошибка записи в файл: " + fileName);
                }
            }
        }
        out.close();
    }

    void BatchRepository::loadFromFile() {
        ifstream in(fileName);
        if (!in.is_open()) {
            return;
        }
        items.clear();
        string line;
        while (getline(in, line)) {
            if (trim(line).empty()) continue;
            stringstream ss(line);
            string idStr, prodIdStr, suppIdStr, qtyStr, dateStr;
            if (!getline(ss, idStr, '|') || !getline(ss, prodIdStr, '|') ||
                !getline(ss, suppIdStr, '|') || !getline(ss, qtyStr, '|') ||
                !getline(ss, dateStr)) {
                continue;
            }
            int id = stoi(idStr);
            int prodId = stoi(prodIdStr);
            int suppId = stoi(suppIdStr);
            int qty = stoi(qtyStr);

            shared_ptr<Product> prod = productManager ? productManager->getProductById(prodId) : nullptr;
            shared_ptr<Supplier> supp = supplierManager ? supplierManager->getSupplierById(suppId) : nullptr;

            items.push_back(make_shared<Batch>(id, prod, supp, qty, dateStr));
        }
        if (in.bad()) {
            throw FileException("Ошибка чтения из файла: " + fileName);
        }
        in.close();
    }

    vector<shared_ptr<Batch>> BatchRepository::findByProductName(const string& name) const {
        string q = toLowerUtf8(trim(name));
        return filterItems(items, [&q](const shared_ptr<Batch>& b) {
            return b->getProduct() &&
                   toLowerUtf8(b->getProduct()->getName()).find(q) != string::npos;
        });
    }

    vector<shared_ptr<Batch>> BatchRepository::findBySupplierName(const string& name) const {
        string q = toLowerUtf8(trim(name));
        return filterItems(items, [&q](const shared_ptr<Batch>& b) {
            return b->getSupplier() &&
                   toLowerUtf8(b->getSupplier()->getName()).find(q) != string::npos;
        });
    }

    vector<shared_ptr<Batch>> BatchRepository::findByQuantityRange(int minQty, int maxQty) const {
        return filterItems(items, [minQty, maxQty](const shared_ptr<Batch>& b) {
            return b->getQuantity() >= minQty && b->getQuantity() <= maxQty;
        });
    }

    int BatchRepository::getTotalQuantity() const {
        int total = 0;
        for (const auto& b : items) {
            if (b) total += b->getQuantity();
        }
        return total;
    }

} // namespace WarehouseCore
