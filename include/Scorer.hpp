#pragma once

#include "InvertedIndex.hpp"

#include <memory>
#include <string>

namespace ms {

// Strategy interface: different ranking functions can be plugged into the engine.
class Scorer {
public:
    virtual ~Scorer() = default;
    virtual std::string name() const = 0;
    virtual double score(const InvertedIndex& index, const Posting& posting,
                         std::size_t docFreq) const = 0;
};

class TfIdfScorer final : public Scorer {
public:
    std::string name() const override { return "tf-idf"; }
    double score(const InvertedIndex& index, const Posting& p, std::size_t docFreq) const override;
};

class Bm25Scorer final : public Scorer {
public:
    explicit Bm25Scorer(double k1 = 1.2, double b = 0.75) : k1_(k1), b_(b) {}
    std::string name() const override { return "bm25"; }
    double score(const InvertedIndex& index, const Posting& p, std::size_t docFreq) const override;
private:
    double k1_;
    double b_;
};

std::unique_ptr<Scorer> makeScorer(const std::string& name);

} // namespace ms
