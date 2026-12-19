#pragma once

#include "InvertedIndex.hpp"
#include "Scorer.hpp"

#include <memory>
#include <string>
#include <vector>

namespace ms {

struct SearchResult {
    DocId doc;
    std::string name;
    double score;
};

enum class QueryMode { Any, All };   // OR / AND semantics

class SearchEngine {
public:
    SearchEngine(const InvertedIndex& index, std::unique_ptr<Scorer> scorer);

    std::vector<SearchResult> search(const std::string& query, std::size_t topK = 10,
                                     QueryMode mode = QueryMode::Any) const;
    void setScorer(std::unique_ptr<Scorer> scorer);
    const Scorer& scorer() const { return *scorer_; }

private:
    const InvertedIndex& index_;
    std::unique_ptr<Scorer> scorer_;
};

} // namespace ms
