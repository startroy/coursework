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
            try {
                string idClean = trim(idStr);
                string prodClean = trim(prodIdStr);
                string suppClean = trim(suppIdStr);
                string qtyClean = trim(qtyStr);
                size_t p1 = 0, p2 = 0, p3 = 0, p4 = 0;
                int id = stoi(idClean, &p1);
                int prodId = stoi(prodClean, &p2);
                int suppId = stoi(suppClean, &p3);
                int qty = stoi(qtyClean, &p4);

                if (p1 != idClean.size() || p2 != prodClean.size() ||
                    p3 != suppClean.size() || p4 != qtyClean.size() ||
                    id <= 0 || qty < 0) {
                    continue;
                }

                shared_ptr<Product> prod = productManager ? productManager->getProductById(prodId) : nullptr;
                shared_ptr<Supplier> supp = supplierManager ? supplierManager->getSupplierById(suppId) : nullptr;

                addItem(make_shared<Batch>(id, prod, supp, qty, trim(dateStr)));
            }
            catch (const exception&) {
                continue; // Пропускаем повреждённую или дублирующуюся строку
            }
        }
        if (in.bad()) {
            throw FileException("Ошибка чтения из файла: " + fileName);
        }
        in.close();
    }

    vector<shared_ptr<Batch>> BatchRepository::findByProductName(const string& name) const {
        string q = toLowerUtf8(trim(name));
        return findWhere([&q](const shared_ptr<Batch>& b) {
            return b->getProduct() &&
                   toLowerUtf8(b->getProduct()->getName()).find(q) != string::npos;
        });
    }

    vector<shared_ptr<Batch>> BatchRepository::findBySupplierName(const string& name) const {
        string q = toLowerUtf8(trim(name));
        return findWhere([&q](const shared_ptr<Batch>& b) {
            return b->getSupplier() &&
                   toLowerUtf8(b->getSupplier()->getName()).find(q) != string::npos;
        });
    }

    vector<shared_ptr<Batch>> BatchRepository::findByQuantityRange(int minQty, int maxQty) const {
        return findWhere([minQty, maxQty](const shared_ptr<Batch>& b) {
            return b->getQuantity() >= minQty && b->getQuantity() <= maxQty;
        });
    }

    bool BatchRepository::clearProductReference(int productId) {
        bool updated = false;
        for (const auto& b : items) {
            if (b && b->getProduct() && b->getProduct()->getId() == productId) {
                b->setProduct(nullptr);
                updated = true;
            }
        }
        return updated;
    }

    bool BatchRepository::clearSupplierReference(int supplierId) {
        bool updated = false;
        for (const auto& b : items) {
            if (b && b->getSupplier() && b->getSupplier()->getId() == supplierId) {
                b->setSupplier(nullptr);
                updated = true;
            }
        }
        return updated;
    }

    int BatchRepository::getTotalQuantity() const {
        int total = 0;
        for (const auto& b : items) {
            if (b) total += b->getQuantity();
        }
        return total;
    }

} // namespace WarehouseCore
