// Unit tests for the dispensary core. No framework: exit code 1 on any failure.
#include <cmath>
#include <iostream>
#include <memory>
#include <string>

#include "Pharmacy.hpp"

namespace {
int failures = 0;
int checks = 0;

void check(bool condition, const std::string& what) {
    ++checks;
    if (!condition) {
        ++failures;
        std::cout << "FAIL: " << what << '\n';
    }
}

void checkNear(double actual, double expected, const std::string& what) {
    check(std::fabs(actual - expected) < 1e-6,
          what + " (expected " + std::to_string(expected) + ", got " + std::to_string(actual) + ")");
}

Pharmacy makePharmacy() {
    Pharmacy pharmacy;
    auto augmentin = std::make_unique<PrescriptionMedicine>(
        201, "Augmentin 1g", "Amoxicillin / Clavulanic Acid", 95.0, "Dr. Fathy");
    augmentin->restock("2028-02", 10);
    augmentin->restock("2027-08", 40);   // earlier expiry added second on purpose
    pharmacy.addMedicine(std::move(augmentin));

    auto panadol = std::make_unique<OTCMedicine>(202, "Panadol Extra",
                                                 "Paracetamol / Caffeine", 45.0);
    panadol->restock("2028-01", 120);
    pharmacy.addMedicine(std::move(panadol));

    pharmacy.addPatient(Patient("P-1", "Insured Patient", {}, true));
    pharmacy.addPatient(Patient("P-2", "Cash Patient", {}, false));
    pharmacy.addPatient(Patient("P-3", "Allergic Patient", {"amoxicillin"}, false));
    return pharmacy;
}
}  // namespace

int main() {
    Pharmacy pharmacy = makePharmacy();

    // --- batches ---------------------------------------------------------
    Medicine* augmentin = pharmacy.find(201);
    check(augmentin != nullptr, "SKU 201 loaded");
    check(augmentin->stock() == 50, "stock is the sum of batches");
    check(augmentin->soonestExpiry() == "2027-08", "batches are sorted earliest-first");
    check(augmentin->requiresDoctor(), "prescription medicine requires a doctor");
    check(!pharmacy.find(202)->requiresDoctor(), "OTC medicine does not");

    // --- FIFO dispensing --------------------------------------------------
    check(augmentin->dispense(45), "dispensing 45 units succeeds");
    check(augmentin->stock() == 5, "five units left");
    check(augmentin->soonestExpiry() == "2028-02",
          "the 2027-08 batch was consumed first (FIFO)");
    check(!augmentin->dispense(99), "dispensing more than stock fails");

    // --- pricing ----------------------------------------------------------
    checkNear(pharmacy.find(202)->priceFor(2, false), 90.0, "cash price is list price");
    checkNear(pharmacy.find(202)->priceFor(2, true), 72.0, "insured price is 20% off");

    // --- allergy screening -------------------------------------------------
    const auto allergy = pharmacy.dispense(201, 1, "P-3", "Dr. Fathy");
    check(!allergy.ok, "allergy blocks the dispense");
    check(allergy.message.find("allergic") != std::string::npos, "message explains the allergy");

    // --- prescription requirement -----------------------------------------
    const auto no_doctor = pharmacy.dispense(201, 1, "P-1", "");
    check(!no_doctor.ok, "prescription medicine without a doctor is refused");
    const auto with_doctor = pharmacy.dispense(201, 1, "P-1", "Dr. Fathy");
    check(with_doctor.ok, "prescription medicine with a doctor goes through");

    // --- stock guard and unknown ids --------------------------------------
    check(!pharmacy.dispense(202, 999, "P-1", "").ok, "over-dispensing is refused");
    check(!pharmacy.dispense(999, 1, "P-1", "").ok, "unknown SKU is refused");
    check(!pharmacy.dispense(202, 1, "P-404", "").ok, "unknown patient is refused");

    // --- expiry alerts -----------------------------------------------------
    // The FIFO test above consumed the 2027-08 batch, so put a short-dated
    // batch back on the shelf and check the alert picks it up.
    pharmacy.find(201)->restock("2027-03", 5);
    const auto expiring = pharmacy.expiringBy("2027-09");
    check(expiring.size() == 1, "one medicine has a batch expiring by 2027-09");
    if (!expiring.empty()) {
        check(expiring[0]->sku() == 201, "it is the Augmentin batch");
        check(expiring[0]->soonestExpiry() == "2027-03", "and the alert names the batch");
    }
    check(pharmacy.expiringBy("2027-01").empty(), "nothing expires by 2027-01");

    // --- persistence -------------------------------------------------------
    pharmacy.saveFormulary("build/test_formulary.csv");
    pharmacy.savePatients("build/test_patients.csv");
    Pharmacy reloaded;
    const auto meds = reloaded.loadFormulary("build/test_formulary.csv");
    const auto people = reloaded.loadPatients("build/test_patients.csv");
    check(meds == 2, "two medicines survive the round trip");
    check(people == 3, "three patients survive the round trip");
    check(reloaded.find(201) != nullptr && reloaded.find(201)->category() == "rx",
          "prescription category survives");
    check(reloaded.find(201)->stock() == pharmacy.find(201)->stock(),
          "stock levels survive");
    const Patient* reloaded_p3 = reloaded.findPatient("P-3");
    check(reloaded_p3 != nullptr, "patient P-3 survives the round trip");
    if (reloaded_p3 != nullptr) {
        check(reloaded_p3->allergies().size() == 1, "one allergy recorded for P-3");
        check(reloaded_p3->allergicTo("Amoxicillin / Clavulanic Acid"),
              "allergies survive the round trip and still match case-insensitively");
    }

    std::cout << (failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED") << " (" << checks
              << " checks, " << failures << " failures)\n";
    return failures == 0 ? 0 : 1;
}
