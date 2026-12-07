#ifndef PATIENT_HPP
#define PATIENT_HPP

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

// A patient record: what they are allergic to, and whether they are insured.
class Patient {
    std::string id_;
    std::string name_;
    std::vector<std::string> allergies_;
    bool insured_ = false;

public:
    Patient() = default;
    Patient(std::string id, std::string name, std::vector<std::string> allergies, bool insured)
        : id_(std::move(id)), name_(std::move(name)),
          allergies_(std::move(allergies)), insured_(insured) {}

    const std::string& id() const { return id_; }
    const std::string& name() const { return name_; }
    const std::vector<std::string>& allergies() const { return allergies_; }
    bool insured() const { return insured_; }

    // Case-insensitive substring match of any recorded allergy against the
    // active ingredient, so "amoxicillin" catches "Amoxicillin / Clavulanic Acid".
    bool allergicTo(const std::string& ingredient) const {
        std::string needle = lower(ingredient);
        for (const auto& allergy : allergies_) {
            const std::string hay = lower(allergy);
            if (!hay.empty() && needle.find(hay) != std::string::npos) return true;
        }
        return false;
    }

    std::string toCsv() const {
        std::string out = id_ + ',' + name_ + ',' + (insured_ ? "1" : "0") + ',';
        for (std::size_t i = 0; i < allergies_.size(); ++i) {
            if (i) out += '|';
            out += allergies_[i];
        }
        return out;
    }

    static Patient fromCsv(const std::string& line) {
        const auto f = split(line);
        Patient p;
        if (f.size() > 0) p.id_ = f[0];
        if (f.size() > 1) p.name_ = f[1];
        if (f.size() > 2) p.insured_ = f[2] == "1";
        if (f.size() > 3 && !f[3].empty()) {
            std::string current;
            for (char c : f[3]) {
                if (c == '|') {
                    p.allergies_.push_back(current);
                    current.clear();
                } else {
                    current.push_back(c);
                }
            }
            if (!current.empty()) p.allergies_.push_back(current);
        }
        return p;
    }

private:
    static std::string lower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    static std::vector<std::string> split(const std::string& line) {
        std::vector<std::string> parts;
        std::string current;
        for (char c : line) {
            if (c == ',') {
                parts.push_back(current);
                current.clear();
            } else {
                current.push_back(c);
            }
        }
        parts.push_back(current);
        return parts;
    }
};

#endif
