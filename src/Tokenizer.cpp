#include "Tokenizer.hpp"

#include <cctype>

namespace ms {

Tokenizer::Tokenizer()
    : stopWords_{"a", "an", "and", "are", "as", "at", "be", "by", "for", "from", "in",
                 "is", "it", "of", "on", "or", "that", "the", "to", "was", "with"} {}

Tokenizer::Tokenizer(std::unordered_set<std::string> stopWords)
    : stopWords_(std::move(stopWords)) {}

std::vector<std::string> Tokenizer::tokenize(std::string_view text) const {
    std::vector<std::string> tokens;
    std::string current;
    auto flush = [&] {
        if (!current.empty() && stopWords_.count(current) == 0) tokens.push_back(current);
        current.clear();
    };
    for (unsigned char c : text) {
        if (std::isalnum(c)) current.push_back(static_cast<char>(std::tolower(c)));
        else flush();
    }
    flush();
    return tokens;
}

} // namespace ms
