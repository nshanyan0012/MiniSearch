#include "SearchEngine.hpp"

#include <algorithm>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace ms {

SearchEngine::SearchEngine(const InvertedIndex& index, std::unique_ptr<Scorer> scorer)
    : index_(index), scorer_(std::move(scorer)) {
    if (!scorer_) throw std::invalid_argument("scorer must not be null");
}

void SearchEngine::setScorer(std::unique_ptr<Scorer> scorer) {
    if (!scorer) throw std::invalid_argument("scorer must not be null");
    scorer_ = std::move(scorer);
}

std::vector<SearchResult> SearchEngine::search(const std::string& query, std::size_t topK,
                                               QueryMode mode) const {
    auto terms = index_.tokenizer().tokenize(query);
    // Remove duplicate query terms while keeping order.
    std::unordered_set<std::string> seen;
    terms.erase(std::remove_if(terms.begin(), terms.end(),
                               [&](const std::string& t) { return !seen.insert(t).second; }),
                terms.end());
    if (terms.empty()) return {};

    std::unordered_map<DocId, double> scores;
    std::unordered_map<DocId, std::size_t> matchedTerms;

    for (const auto& term : terms) {
        const auto* list = index_.postings(term);
        if (!list) {
            if (mode == QueryMode::All) return {};   // an AND query needs every term
            continue;
        }
        for (const auto& p : *list) {
            scores[p.doc] += scorer_->score(index_, p, list->size());
            ++matchedTerms[p.doc];
        }
    }

    std::vector<SearchResult> results;
    results.reserve(scores.size());
    for (const auto& [doc, score] : scores) {
        if (mode == QueryMode::All && matchedTerms[doc] != terms.size()) continue;
        results.push_back({doc, index_.document(doc).name, score});
    }

    auto byScore = [](const SearchResult& a, const SearchResult& b) {
        return a.score != b.score ? a.score > b.score : a.doc < b.doc;
    };
    const std::size_t k = std::min(topK, results.size());
    std::partial_sort(results.begin(), results.begin() + static_cast<std::ptrdiff_t>(k),
                      results.end(), byScore);
    results.resize(k);
    return results;
}

} // namespace ms
