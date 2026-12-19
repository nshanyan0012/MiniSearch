#pragma once

#include "Tokenizer.hpp"

#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace ms {

using DocId = std::uint32_t;

struct Document {
    DocId id;
    std::string name;      // file path or title
    std::size_t length;    // number of tokens
};

struct Posting {
    DocId doc;
    std::uint32_t termFreq;
};

// term -> list of (document, frequency) pairs, sorted by DocId.
class InvertedIndex {
public:
    explicit InvertedIndex(Tokenizer tokenizer = Tokenizer{});

    DocId addDocument(const std::string& name, const std::string& text);
    std::size_t addDirectory(const std::filesystem::path& dir,
                             const std::vector<std::string>& extensions = {".txt", ".md"});

    const std::vector<Posting>* postings(const std::string& term) const;
    const Document& document(DocId id) const { return docs_.at(id); }
    std::size_t documentCount() const noexcept { return docs_.size(); }
    std::size_t termCount() const noexcept { return index_.size(); }
    double averageDocLength() const noexcept;
    const Tokenizer& tokenizer() const noexcept { return tokenizer_; }

    // Binary persistence so a large corpus does not need re-indexing.
    void save(const std::filesystem::path& file) const;
    static InvertedIndex load(const std::filesystem::path& file);

private:
    Tokenizer tokenizer_;
    std::vector<Document> docs_;
    std::unordered_map<std::string, std::vector<Posting>> index_;
    std::size_t totalTokens_ = 0;
};

} // namespace ms
