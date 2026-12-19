#include "InvertedIndex.hpp"

#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>

namespace ms {

namespace fs = std::filesystem;

namespace {

constexpr char kMagic[4] = {'M', 'S', 'I', '1'};

template <typename T>
void writePod(std::ostream& os, const T& value) {
    os.write(reinterpret_cast<const char*>(&value), sizeof(T));
}

template <typename T>
T readPod(std::istream& is) {
    T value{};
    if (!is.read(reinterpret_cast<char*>(&value), sizeof(T)))
        throw std::runtime_error("index file is truncated");
    return value;
}

void writeString(std::ostream& os, const std::string& s) {
    writePod<std::uint32_t>(os, static_cast<std::uint32_t>(s.size()));
    os.write(s.data(), static_cast<std::streamsize>(s.size()));
}

std::string readString(std::istream& is) {
    const auto len = readPod<std::uint32_t>(is);
    std::string s(len, '\0');
    if (!is.read(s.data(), len)) throw std::runtime_error("index file is truncated");
    return s;
}

} // namespace

InvertedIndex::InvertedIndex(Tokenizer tokenizer) : tokenizer_(std::move(tokenizer)) {}

DocId InvertedIndex::addDocument(const std::string& name, const std::string& text) {
    const auto id = static_cast<DocId>(docs_.size());
    const auto tokens = tokenizer_.tokenize(text);

    std::unordered_map<std::string, std::uint32_t> freq;
    for (const auto& t : tokens) ++freq[t];
    for (auto& [term, count] : freq) index_[term].push_back({id, count});  // ids grow → stays sorted

    docs_.push_back({id, name, tokens.size()});
    totalTokens_ += tokens.size();
    return id;
}

std::size_t InvertedIndex::addDirectory(const fs::path& dir, const std::vector<std::string>& extensions) {
    if (!fs::is_directory(dir)) throw std::invalid_argument("not a directory: " + dir.string());

    std::vector<fs::path> files;
    for (const auto& entry : fs::recursive_directory_iterator(dir)) {
        if (!entry.is_regular_file()) continue;
        const auto ext = entry.path().extension().string();
        if (std::find(extensions.begin(), extensions.end(), ext) != extensions.end())
            files.push_back(entry.path());
    }
    std::sort(files.begin(), files.end());   // deterministic document ids

    for (const auto& file : files) {
        std::ifstream in(file);
        std::ostringstream buffer;
        buffer << in.rdbuf();
        addDocument(file.string(), buffer.str());
    }
    return files.size();
}

const std::vector<Posting>* InvertedIndex::postings(const std::string& term) const {
    auto it = index_.find(term);
    return it == index_.end() ? nullptr : &it->second;
}

double InvertedIndex::averageDocLength() const noexcept {
    return docs_.empty() ? 0.0 : static_cast<double>(totalTokens_) / static_cast<double>(docs_.size());
}

void InvertedIndex::save(const fs::path& file) const {
    std::ofstream out(file, std::ios::binary);
    if (!out) throw std::runtime_error("cannot open for writing: " + file.string());

    out.write(kMagic, sizeof(kMagic));
    writePod<std::uint32_t>(out, static_cast<std::uint32_t>(docs_.size()));
    for (const auto& d : docs_) {
        writeString(out, d.name);
        writePod<std::uint64_t>(out, d.length);
    }

    // Sorted terms make the file deterministic (same corpus → identical bytes).
    std::map<std::string, const std::vector<Posting>*> sorted;
    for (const auto& [term, list] : index_) sorted.emplace(term, &list);

    writePod<std::uint32_t>(out, static_cast<std::uint32_t>(sorted.size()));
    for (const auto& [term, list] : sorted) {
        writeString(out, term);
        writePod<std::uint32_t>(out, static_cast<std::uint32_t>(list->size()));
        for (const auto& p : *list) {
            writePod(out, p.doc);
            writePod(out, p.termFreq);
        }
    }
}

InvertedIndex InvertedIndex::load(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open for reading: " + file.string());

    char magic[4];
    if (!in.read(magic, sizeof(magic)) || !std::equal(magic, magic + 4, kMagic))
        throw std::runtime_error("not a MiniSearch index file");

    InvertedIndex idx;
    const auto docCount = readPod<std::uint32_t>(in);
    idx.docs_.reserve(docCount);
    for (DocId i = 0; i < docCount; ++i) {
        auto name = readString(in);
        const auto length = static_cast<std::size_t>(readPod<std::uint64_t>(in));
        idx.docs_.push_back({i, std::move(name), length});
        idx.totalTokens_ += length;
    }

    const auto termCount = readPod<std::uint32_t>(in);
    idx.index_.reserve(termCount);
    for (std::uint32_t t = 0; t < termCount; ++t) {
        auto term = readString(in);
        const auto n = readPod<std::uint32_t>(in);
        std::vector<Posting> list;
        list.reserve(n);
        for (std::uint32_t k = 0; k < n; ++k) {
            const auto doc = readPod<DocId>(in);
            const auto tf  = readPod<std::uint32_t>(in);
            list.push_back({doc, tf});
        }
        idx.index_.emplace(std::move(term), std::move(list));
    }
    return idx;
}

} // namespace ms
