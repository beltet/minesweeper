#pragma once

#include <cstdint>
#include <random>
#include <vector>

class Rng {
public:
    virtual ~Rng() = default;
    virtual int uniform(int n) = 0;  // precondition: n > 0
};

class StdRng : public Rng {
public:
    explicit StdRng(uint32_t seed);
    int uniform(int n) override;
private:
    std::mt19937 engine_;
};

class SeqRng : public Rng {
public:
    explicit SeqRng(std::vector<int> values);
    int uniform(int n) override;  // returns values[i % size] % n
private:
    std::vector<int> values_;
    size_t i_ = 0;
};

// ---- SeqRng inline ----

inline SeqRng::SeqRng(std::vector<int> values)
    : values_(std::move(values)) {}

inline int SeqRng::uniform(int n) {
    if (values_.empty()) {
        return 0;
    }
    int v = values_[i_ % values_.size()];
    ++i_;
    return (v < 0) ? (-(v % n)) % n : (v % n);
}

inline StdRng::StdRng(uint32_t seed)
    : engine_(seed) {}

inline int StdRng::uniform(int n) {
    std::uniform_int_distribution<int> dist(0, n - 1);
    return dist(engine_);
}
