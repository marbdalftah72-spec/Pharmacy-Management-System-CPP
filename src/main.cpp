// Pharmacy dispensary terminal.
//
// Line-oriented so a session can be scripted:
//   list | dispense <sku> <qty> <patient> [doctor] | alerts <YYYY-MM> |
//   stock <sku> <expiry> <qty> | patients | save | quit
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include "Pharmacy.hpp"

int main() {
    Pharmacy pharmacy;
    try {
        const auto meds = pharmacy.loadFormulary("data/formulary.csv");
        const auto people = pharmacy.loadPatients("data/patients.csv");
        std::cout << "formulary: " << meds << " medicines, " << people << " patients\n";
    } catch (const std::exception& e) {
        std::cout << "startup failed: " << e.what() << '\n';
        return 1;
    }

    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream in(line);
        std::string command;
        in >> command;
        if (command.empty() || command[0] == '#') continue;

        try {
            if (command == "list") {
                std::cout << "SKU  BRAND                  INGREDIENT                    TYPE  STOCK  SOONEST\n";
                for (const auto& medicine : pharmacy.catalog()) {
                    std::cout << std::left << std::setw(5) << medicine->sku() << std::setw(23)
                              << medicine->brand() << std::setw(30) << medicine->ingredient()
                              << std::setw(6) << medicine->category() << std::setw(7)
                              << medicine->stock() << medicine->soonestExpiry() << '\n';
                }
                std::cout << "inventory value: " << std::fixed << std::setprecision(2)
                          << pharmacy.inventoryValue() << " EGP\n";
            } else if (command == "dispense") {
                int sku = 0, qty = 0;
                std::string patient, doctor;
                in >> sku >> qty >> patient >> doctor;
                const auto result = pharmacy.dispense(sku, qty, patient, doctor, "data/sales.csv");
                if (result.ok) {
                    std::cout << result.message << " — charged " << std::fixed
                              << std::setprecision(2) << result.charged << " EGP\n";
                } else {
                    std::cout << result.message << '\n';
                }
            } else if (command == "alerts") {
                std::string cutoff;
                in >> cutoff;
                const auto items = pharmacy.expiringBy(cutoff);
                std::cout << items.size() << " medicine(s) with a batch expiring by " << cutoff
                          << '\n';
                for (const auto* medicine : items) {
                    std::cout << "  " << medicine->sku() << "  " << medicine->brand() << "  batch "
                              << medicine->soonestExpiry() << '\n';
                }
            } else if (command == "stock") {
                int sku = 0, qty = 0;
                std::string expiry;
                in >> sku >> expiry >> qty;
                if (auto* medicine = pharmacy.find(sku)) {
                    medicine->restock(expiry, qty);
                    std::cout << medicine->brand() << " now " << medicine->stock() << " units\n";
                } else {
                    std::cout << "no such SKU: " << sku << '\n';
                }
            } else if (command == "patients") {
                for (const auto& patient : pharmacy.patients()) {
                    std::cout << "  " << patient.id() << "  " << patient.name()
                              << (patient.insured() ? "  [insured]" : "  [cash]") << "  allergies:";
                    if (patient.allergies().empty()) std::cout << " none";
                    for (const auto& allergy : patient.allergies()) std::cout << ' ' << allergy;
                    std::cout << '\n';
                }
            } else if (command == "save") {
                pharmacy.saveFormulary("data/formulary.csv");
                std::cout << "formulary saved\n";
            } else if (command == "quit") {
                pharmacy.saveFormulary("data/formulary.csv");
                std::cout << "bye\n";
                return 0;
            } else {
                std::cout << "unknown command: " << command << '\n';
            }
        } catch (const std::exception& e) {
            std::cout << "error: " << e.what() << '\n';
        }
    }
    return 0;
}
