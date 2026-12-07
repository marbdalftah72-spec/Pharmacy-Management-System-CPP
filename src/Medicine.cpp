#include "Medicine.hpp"

#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace {
std::vector<std::string> split(const std::string& line, char sep = ',') {
    std::vector<std::string> parts;
    std::string current;
    for (char c : line) {
        if (c == sep) {
            parts.push_back(current);
            current.clear();
        } else {
            current.push_back(c);
        }
    }
    parts.push_back(current);
    return parts;
}
}  // namespace

Medicine::Medicine(int sku, std::string brand, std::string ingredient, double unit_price)
    : sku_(sku), brand_(std::move(brand)), ingredient_(std::move(ingredient)),
      unit_price_(unit_price) {}

int Medicine::stock() const {
    int total = 0;
    for (const auto& batch : batches_) total += batch.qty;
    return total;
}

void Medicine::restock(const std::string& expiry, int qty) {
    if (qty <= 0) return;
    for (auto& batch : batches_) {
        if (batch.expiry == expiry) {
            batch.qty += qty;
            return;
        }
    }
    batches_.push_back({expiry, qty});
    std::sort(batches_.begin(), batches_.end(),
              [](const Batch& a, const Batch& b) { return a.expiry < b.expiry; });
}

bool Medicine::dispense(int qty) {
    if (qty <= 0 || stock() < qty) return false;
    int remaining = qty;
    for (auto& batch : batches_) {   // earliest expiry first
        const int take = std::min(batch.qty, remaining);
        batch.qty -= take;
        remaining -= take;
        if (remaining == 0) break;
    }
    batches_.erase(std::remove_if(batches_.begin(), batches_.end(),
                                  [](const Batch& b) { return b.qty == 0; }),
                   batches_.end());
    return true;
}

const std::string& Medicine::soonestExpiry() const {
    static const std::string empty;
    return batches_.empty() ? empty : batches_.front().expiry;
}

bool Medicine::expiringBy(const std::string& cutoff) const {
    return !batches_.empty() && batches_.front().expiry <= cutoff;
}

double Medicine::priceFor(int qty, bool insured) const {
    const double discount = insured ? 0.20 : 0.0;   // 20% for insured patients
    return unit_price_ * qty * (1.0 - discount);
}

std::string Medicine::toCsv() const {
    std::ostringstream out;
    out << sku_ << ',' << brand_ << ',' << ingredient_ << ',' << unit_price_ << ','
        << category() << ',';
    if (auto* rx = dynamic_cast<const PrescriptionMedicine*>(this)) {
        out << rx->defaultDoctor();
    }
    out << ',';
    for (std::size_t i = 0; i < batches_.size(); ++i) {
        if (i) out << '|';
        out << batches_[i].expiry << ':' << batches_[i].qty;
    }
    return out.str();
}

std::unique_ptr<Medicine> Medicine::fromCsv(const std::string& line) {
    const auto f = split(line);
    if (f.size() < 6) throw std::runtime_error("malformed formulary line: " + line);
    const int sku = std::stoi(f[0]);
    const std::string brand = f[1];
    const std::string ingredient = f[2];
    const double price = std::stod(f[3]);
    std::unique_ptr<Medicine> medicine;
    if (f[4] == "rx") {
        medicine = std::make_unique<PrescriptionMedicine>(sku, brand, ingredient, price, f[5]);
    } else {
        medicine = std::make_unique<OTCMedicine>(sku, brand, ingredient, price);
    }
    if (f.size() > 6 && !f[6].empty()) {
        std::string current;
        for (char c : f[6]) {
            if (c == '|') {
                const auto pos = current.find(':');
                if (pos != std::string::npos) {
                    medicine->restock(current.substr(0, pos), std::stoi(current.substr(pos + 1)));
                }
                current.clear();
            } else {
                current.push_back(c);
            }
        }
        const auto pos = current.find(':');
        if (pos != std::string::npos) {
            medicine->restock(current.substr(0, pos), std::stoi(current.substr(pos + 1)));
        }
    }
    return medicine;
}
