# 💊 Pharmacy Management & Dispensing System in C++17

[![C++](https://img.shields.io/badge/C%2B%2B-17-blue.svg?logo=c%2B%2B)](https://isocpp.org/)
[![Build](https://img.shields.io/badge/build-make-brightgreen.svg)](#build-and-run)
[![Tests](https://img.shields.io/badge/tests-29%20checks%20passing-brightgreen.svg)](#tests)
[![Dependencies](https://img.shields.io/badge/dependencies-none%20beyond%20the%20STL-lightgrey.svg)](#build-and-run)
[![License](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

A dispensary terminal for a pharmacy: a medicine catalogue split into over-the-counter and
prescription items, batch-level stock dispensed **first-expired-first-out**, a patient
register with allergy screening, insurance pricing, expiry alerts and CSV persistence.

Written for the *Object-Oriented Programming* course at the Faculty of Engineering, New
Ismailia National University (NINU) — **Ammar Abdelfattah**.

---

## Build and run

```bash
git clone https://github.com/marbdalftah72-spec/Pharmacy-Management-System-CPP.git
cd Pharmacy-Management-System-CPP
make          # builds build/pharmacy and build/tests
make test     # 29 checks
make run      # interactive terminal
```

## A real session

```text
$ printf 'list\npatients\ndispense 202 2 P-1002\ndispense 202 2 P-1001\ndispense 201 2 P-1003 Dr.Fathy\ndispense 201 2 P-1001 Dr.H.Fathy\ndispense 201 2 P-1001\nalerts 2027-03\nquit\n' | ./build/pharmacy
formulary: 5 medicines, 3 patients
SKU  BRAND                  INGREDIENT                    TYPE  STOCK  SOONEST
201  Augmentin 1g           Amoxicillin / Clavulanic Acid rx    50     2027-08
202  Panadol Extra          Paracetamol / Caffeine        otc   120    2028-01
203  Concor 5mg             Bisoprolol Fumarate           rx    80     2027-05
204  Ventolin Inhaler       Salbutamol                    rx    15     2027-02
205  Vitamin D3 5000IU      Cholecalciferol               otc   75     2026-12
inventory value: 26850.00 EGP
  P-1001  Ammar Abdelfattah  [insured]  allergies: penicillin
  P-1002  Nour Hassan  [cash]  allergies: none
  P-1003  Mariam Saleh  [insured]  allergies: amoxicillin latex
dispensed 2 x Panadol Extra from batch 2028-01 — charged 90.00 EGP
dispensed 2 x Panadol Extra from batch 2028-01 (insured -20%) — charged 72.00 EGP
REFUSED: Mariam Saleh is allergic to Amoxicillin / Clavulanic Acid
dispensed 2 x Augmentin 1g from batch 2027-08 (insured -20%) — charged 152.00 EGP
REFUSED: Augmentin 1g needs a prescription
2 medicine(s) with a batch expiring by 2027-03
  204  Ventolin Inhaler  batch 2027-02
  205  Vitamin D3 5000IU  batch 2026-12
bye
```

The session shows the four rules doing their work: the insured patient pays 72.00 instead
of 90.00, the allergy record blocks Mariam Saleh from the amoxicillin product, a
prescription item is refused without a doctor and accepted with one, and the expiry alert
lists the two batches that fall due first.

## Commands

| Command | What it does |
|---|---|
| `list` | catalogue with stock, category and soonest expiry |
| `patients` | patient register with insurance status and allergies |
| `dispense <sku> <qty> <patient> [doctor]` | screen, dispense FIFO, price, log the sale |
| `alerts <YYYY-MM>` | medicines with a batch expiring by that month |
| `stock <sku> <expiry> <qty>` | add a batch |
| `save` / `quit` | write the formulary back to `data/formulary.csv` |

## Design

```
Medicine (abstract)                    Pharmacy
├── OTCMedicine            category()  ├── catalogue  vector<unique_ptr<Medicine>>
└── PrescriptionMedicine   doctor req. ├── patients   vector<Patient>
      batches_: vector<Batch>          ├── dispense()  allergy -> prescription -> stock
      dispense() FIFO by expiry        ├── expiringBy(cutoff)
      priceFor(qty, insured)           └── load/save (CSV)
```

- **Batch-level stock.** Stock is a list of `(expiry, qty)` batches kept sorted by expiry,
  so dispensing always consumes the batch that expires first. That is the part a single
  integer stock counter cannot express.
- **Polymorphism with a purpose.** `requiresDoctor()` is virtual: the dispenser asks the
  medicine, not a type flag, whether a prescription is needed.
- **Patient safety.** `Patient::allergicTo()` matches recorded allergies against the active
  ingredient, case-insensitively, before any stock is touched.
- **Persistence.** `data/formulary.csv` carries category-specific columns and the batch
  list (`2027-08:40|2028-02:10`); `data/patients.csv` carries the insurance flag and
  pipe-separated allergies. Both round-trip through `load`/`save`.

## Tests

```bash
make test
# ALL TESTS PASSED (29 checks, 0 failures)
```

`tests/test_pharmacy.cpp` covers:

- batch sorting, summed stock, and FIFO consumption (the 2027-08 batch goes before 2028-02)
- refusing to dispense more than is in stock
- cash vs insured pricing (20% off)
- allergy refusal, with the message naming the ingredient
- the prescription requirement, refused without a doctor and accepted with one
- unknown SKU and unknown patient rejections
- expiry alerts against a cutoff month, including the empty case
- a CSV round trip that preserves category, stock levels and allergies

## Limitations (worth knowing)

- **The allergy check is a substring match on the active ingredient, not a drug-class
  database.** It catches `amoxicillin` inside "Amoxicillin / Clavulanic Acid", but a
  recorded *penicillin* allergy would not block amoxicillin even though it medically
  should. A real system needs a class table; this one is honest about not having it.
- Expiry dates are month-precision strings (`YYYY-MM`) compared lexicographically, which is
  correct for that format but not a date library.
- Expired batches are reported, not removed automatically: the pharmacist decides.
- Storage is CSV; there is no database, no concurrency control and no audit trail beyond the
  appended sales log.

## License

MIT — see [LICENSE](LICENSE).


---

## 📸 Project Snapshot

<p align="center">
  <a href="https://marbdalftah72-spec.github.io/portfolio/">
    <img src="https://capsule-render.vercel.app/api?type=waving&color=0:0f172a,50:1e3a8a,100:2563eb&height=180&section=header&text=Pharmacy%20System%20C%2B%2B&fontSize=38&fontColor=ffffff&fontAlignY=38&desc=C%2B%2B17%20%7C%20OOP%20%7C%20CSV%20%7C%20CLI&descAlignY=58&descSize=16" alt="Pharmacy System C++ project cover" />
  </a>
</p>

<p align="center">
  <a href="https://github.com/marbdalftah72-spec/Pharmacy-Management-System-CPP">
    <img src="https://github-readme-stats.vercel.app/api/pin/?username=marbdalftah72-spec&repo=Pharmacy-Management-System-CPP&theme=tokyonight&hide_border=true" alt="Pharmacy System C++ repository card" />
  </a>
</p>

<p align="center">
  <a href="https://marbdalftah72-spec.github.io/portfolio/">🌐 Portfolio</a> ·
  <a href="https://github.com/marbdalftah72-spec">🐙 GitHub Profile</a>
</p>
