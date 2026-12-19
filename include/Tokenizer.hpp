#pragma once

#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace ms {

// Splits text into lowercase alphanumeric tokens and removes stop words.
class Tokenizer {
public:
    Tokenizer();
    explicit Tokenizer(std::unordered_set<std::string> stopWords);

    std::vector<std::string> tokenize(std::string_view text) const;

private:
    std::unordered_set<std::string> stopWords_;
};

} // namespace ms
