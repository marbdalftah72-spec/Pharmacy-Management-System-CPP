#include "Pharmacy.hpp"

#include <fstream>
#include <iomanip>
#include <stdexcept>

Medicine* Pharmacy::find(int sku) {
    for (auto& medicine : catalog_) {
        if (medicine->sku() == sku) return medicine.get();
    }
    return nullptr;
}

const Medicine* Pharmacy::find(int sku) const {
    for (const auto& medicine : catalog_) {
        if (medicine->sku() == sku) return medicine.get();
    }
    return nullptr;
}

const Patient* Pharmacy::findPatient(const std::string& id) const {
    for (const auto& patient : patients_) {
        if (patient.id() == id) return &patient;
    }
    return nullptr;
}

void Pharmacy::addMedicine(std::unique_ptr<Medicine> medicine) {
    if (find(medicine->sku()) != nullptr) {
        throw std::runtime_error("duplicate SKU: " + std::to_string(medicine->sku()));
    }
    catalog_.push_back(std::move(medicine));
}

void Pharmacy::addPatient(const Patient& patient) { patients_.push_back(patient); }

bool Pharmacy::removeMedicine(int sku) {
    for (auto it = catalog_.begin(); it != catalog_.end(); ++it) {
        if ((*it)->sku() == sku) {
            catalog_.erase(it);
            return true;
        }
    }
    return false;
}

DispenseResult Pharmacy::dispense(int sku, int qty, const std::string& patient_id,
                                  const std::string& doctor, const std::string& log_path) {
    DispenseResult result;
    result.qty = qty;

    Medicine* medicine = find(sku);
    if (medicine == nullptr) {
        result.message = "unknown SKU " + std::to_string(sku);
        return result;
    }
    result.medicine = medicine->brand();

    if (qty <= 0) {
        result.message = "quantity must be positive";
        return result;
    }
    const Patient* patient = findPatient(patient_id);
    if (patient == nullptr) {
        result.message = "unknown patient " + patient_id;
        return result;
    }
    if (patient->allergicTo(medicine->ingredient())) {
        result.message = "REFUSED: " + patient->name() + " is allergic to " +
                         medicine->ingredient();
        return result;
    }
    if (medicine->requiresDoctor() && doctor.empty()) {
        result.message = "REFUSED: " + medicine->brand() + " needs a prescription";
        return result;
    }
    if (medicine->stock() < qty) {
        result.message = "only " + std::to_string(medicine->stock()) + " units in stock";
        return result;
    }

    const std::string batch_used = medicine->soonestExpiry();
    medicine->dispense(qty);
    result.ok = true;
    result.charged = medicine->priceFor(qty, patient->insured());
    result.message = "dispensed " + std::to_string(qty) + " x " + medicine->brand() +
                     " from batch " + batch_used +
                     (patient->insured() ? " (insured -20%)" : "");

    if (!log_path.empty()) {
        std::ofstream out(log_path, std::ios::app);
        if (out) {
            out << std::fixed << std::setprecision(2) << sku << ',' << qty << ','
                << patient->id() << ',' << result.charged << ',' << doctor << '\n';
        }
    }
    return result;
}

std::vector<const Medicine*> Pharmacy::expiringBy(const std::string& cutoff) const {
    std::vector<const Medicine*> out;
    for (const auto& medicine : catalog_) {
        if (medicine->expiringBy(cutoff)) out.push_back(medicine.get());
    }
    return out;
}

double Pharmacy::inventoryValue() const {
    double total = 0.0;
    for (const auto& medicine : catalog_) total += medicine->stock() * medicine->unitPrice();
    return total;
}

std::size_t Pharmacy::loadFormulary(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open formulary: " + path);
    catalog_.clear();
    std::string line;
    std::size_t rows = 0;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        catalog_.push_back(Medicine::fromCsv(line));
        ++rows;
    }
    return rows;
}

void Pharmacy::saveFormulary(const std::string& path) const {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write formulary: " + path);
    for (const auto& medicine : catalog_) out << medicine->toCsv() << '\n';
}

std::size_t Pharmacy::loadPatients(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open patient register: " + path);
    patients_.clear();
    std::string line;
    std::size_t rows = 0;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        patients_.push_back(Patient::fromCsv(line));
        ++rows;
    }
    return rows;
}

void Pharmacy::savePatients(const std::string& path) const {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write patient register: " + path);
    for (const auto& patient : patients_) out << patient.toCsv() << '\n';
}
