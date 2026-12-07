#ifndef PHARMACY_HPP
#define PHARMACY_HPP

#include <memory>
#include <string>
#include <vector>

#include "Medicine.hpp"
#include "Patient.hpp"

// What came back from a dispensing attempt.
struct DispenseResult {
    bool ok = false;
    std::string message;
    double charged = 0.0;
    std::string medicine;
    int qty = 0;
};

// The dispensary: the formulary, the patient register, and the rules that link
// them (allergy screening, prescription requirement, insurance discount).
class Pharmacy {
    std::vector<std::unique_ptr<Medicine>> catalog_;
    std::vector<Patient> patients_;

public:
    Medicine* find(int sku);
    const Medicine* find(int sku) const;
    const Patient* findPatient(const std::string& id) const;

    void addMedicine(std::unique_ptr<Medicine> medicine);
    void addPatient(const Patient& patient);
    bool removeMedicine(int sku);

    std::size_t size() const { return catalog_.size(); }
    const std::vector<std::unique_ptr<Medicine>>& catalog() const { return catalog_; }
    const std::vector<Patient>& patients() const { return patients_; }

    // Checks allergies, the prescription requirement and stock, then dispenses
    // earliest-expiry-first and prices the sale.
    DispenseResult dispense(int sku, int qty, const std::string& patient_id,
                            const std::string& doctor, const std::string& log_path = "");

    std::vector<const Medicine*> expiringBy(const std::string& cutoff) const;
    double inventoryValue() const;

    std::size_t loadFormulary(const std::string& path);
    void saveFormulary(const std::string& path) const;
    std::size_t loadPatients(const std::string& path);
    void savePatients(const std::string& path) const;
};

#endif
