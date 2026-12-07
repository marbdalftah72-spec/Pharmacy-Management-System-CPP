#ifndef MEDICINE_HPP
#define MEDICINE_HPP

#include <memory>
#include <string>
#include <vector>

// One delivery of a medicine: a quantity that expires on a given month.
struct Batch {
    std::string expiry;   // "YYYY-MM"
    int qty = 0;
};

// Base class for anything on the formulary.
//
// Stock is not a single number: it is a list of batches kept in expiry order,
// which is what makes first-expired-first-out dispensing possible.
class Medicine {
protected:
    int sku_;
    std::string brand_;
    std::string ingredient_;   // active ingredient, used for the allergy check
    double unit_price_;
    std::vector<Batch> batches_;   // always sorted by expiry, earliest first

public:
    Medicine(int sku, std::string brand, std::string ingredient, double unit_price);
    virtual ~Medicine() = default;

    int sku() const { return sku_; }
    const std::string& brand() const { return brand_; }
    const std::string& ingredient() const { return ingredient_; }
    double unitPrice() const { return unit_price_; }
    const std::vector<Batch>& batches() const { return batches_; }

    int stock() const;
    void restock(const std::string& expiry, int qty);
    // Removes qty units, earliest expiry first. Returns false if stock is short.
    bool dispense(int qty);

    const std::string& soonestExpiry() const;
    bool expiringBy(const std::string& cutoff) const;

    virtual std::string category() const = 0;      // "otc" or "rx"
    // Prescription medicines need a prescribing doctor; OTC ones ignore it.
    virtual bool requiresDoctor() const { return false; }
    virtual double priceFor(int qty, bool insured) const;

    std::string toCsv() const;                     // sku,brand,ingredient,price,category,extra,batches
    static std::unique_ptr<Medicine> fromCsv(const std::string& line);
};

class OTCMedicine : public Medicine {
public:
    using Medicine::Medicine;
    std::string category() const override { return "otc"; }
};

class PrescriptionMedicine : public Medicine {
    std::string default_doctor_;

public:
    PrescriptionMedicine(int sku, std::string brand, std::string ingredient, double price,
                         std::string default_doctor)
        : Medicine(sku, std::move(brand), std::move(ingredient), price),
          default_doctor_(std::move(default_doctor)) {}

    std::string category() const override { return "rx"; }
    bool requiresDoctor() const override { return true; }
    const std::string& defaultDoctor() const { return default_doctor_; }
};

#endif
