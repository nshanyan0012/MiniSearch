#include "Scorer.hpp"

#include <cmath>
#include <stdexcept>

namespace ms {

double TfIdfScorer::score(const InvertedIndex& index, const Posting& p, std::size_t docFreq) const {
    const double n   = static_cast<double>(index.documentCount());
    const double len = static_cast<double>(index.document(p.doc).length);
    const double tf  = len > 0 ? p.termFreq / len : 0.0;
    const double idf = std::log(n / (1.0 + static_cast<double>(docFreq))) + 1.0;
    return tf * idf;
}

double Bm25Scorer::score(const InvertedIndex& index, const Posting& p, std::size_t docFreq) const {
    const double n   = static_cast<double>(index.documentCount());
    const double df  = static_cast<double>(docFreq);
    const double idf = std::log(1.0 + (n - df + 0.5) / (df + 0.5));
    const double len = static_cast<double>(index.document(p.doc).length);
    const double avg = index.averageDocLength();
    const double tf  = static_cast<double>(p.termFreq);
    const double norm = tf + k1_ * (1.0 - b_ + b_ * (avg > 0 ? len / avg : 1.0));
    return idf * (tf * (k1_ + 1.0)) / norm;
}

std::unique_ptr<Scorer> makeScorer(const std::string& name) {
    if (name == "tfidf" || name == "tf-idf") return std::make_unique<TfIdfScorer>();
    if (name == "bm25") return std::make_unique<Bm25Scorer>();
    throw std::invalid_argument("unknown scorer: " + name);
}

} // namespace ms
