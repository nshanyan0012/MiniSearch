#include "SearchEngine.hpp"

#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>

using namespace ms;

static InvertedIndex sampleIndex() {
    InvertedIndex idx;
    idx.addDocument("cpp.txt", "C++ templates and the STL make generic programming easy. Templates!");
    idx.addDocument("python.txt", "Python is a dynamic language for scripting and data science.");
    idx.addDocument("memory.txt", "Smart pointers in C++ manage memory with RAII.");
    idx.addDocument("db.txt", "A database stores data in tables; indexing makes data lookup fast.");
    return idx;
}

static void testTokenizer() {
    Tokenizer t;
    auto tokens = t.tokenize("The Quick, brown FOX -- is 42!");
    assert((tokens == std::vector<std::string>{"quick", "brown", "fox", "42"}));
}

static void testIndexing() {
    auto idx = sampleIndex();
    assert(idx.documentCount() == 4);
    const auto* p = idx.postings("templates");
    assert(p && p->size() == 1 && (*p)[0].doc == 0 && (*p)[0].termFreq == 2);
    assert(idx.postings("unknownword") == nullptr);
    assert(idx.postings("c")->size() == 2);
}

static void testRanking() {
    auto idx = sampleIndex();
    SearchEngine engine(idx, std::make_unique<Bm25Scorer>());
    auto r = engine.search("data");
    assert(!r.empty() && r[0].name == "db.txt");          // "data" appears twice there

    engine.setScorer(std::make_unique<TfIdfScorer>());
    r = engine.search("templates stl");
    assert(!r.empty() && r[0].name == "cpp.txt");
}

static void testAndQuery() {
    auto idx = sampleIndex();
    SearchEngine engine(idx, makeScorer("bm25"));
    assert(engine.search("c memory", 10, QueryMode::Any).size() == 2);
    auto r = engine.search("c memory", 10, QueryMode::All);
    assert(r.size() == 1 && r[0].name == "memory.txt");
    assert(engine.search("c nonexistent", 10, QueryMode::All).empty());
    assert(engine.search("the and of").empty());           // only stop words
}

static void testPersistence() {
    auto idx = sampleIndex();
    const auto file = std::filesystem::temp_directory_path() / "minisearch_test.idx";
    idx.save(file);
    auto loaded = InvertedIndex::load(file);
    std::filesystem::remove(file);

    assert(loaded.documentCount() == idx.documentCount());
    assert(loaded.termCount() == idx.termCount());
    SearchEngine a(idx, makeScorer("bm25")), b(loaded, makeScorer("bm25"));
    auto ra = a.search("data c++ memory"), rb = b.search("data c++ memory");
    assert(ra.size() == rb.size());
    for (std::size_t i = 0; i < ra.size(); ++i)
        assert(ra[i].doc == rb[i].doc && std::abs(ra[i].score - rb[i].score) < 1e-12);
}

int main() {
    testTokenizer();
    testIndexing();
    testRanking();
    testAndQuery();
    testPersistence();
    std::cout << "All MiniSearch tests passed\n";
    return 0;
}
