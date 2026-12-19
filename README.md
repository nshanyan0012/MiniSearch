# MiniSearch — Full-Text Search Engine (C++17)

A small search engine that indexes text files into an **inverted index** and ranks results with **TF-IDF** or **BM25** (the ranking function used by Elasticsearch / Lucene).

## Features
- Tokenizer with lowercasing and stop-word removal
- Inverted index: `term → [(document, term frequency)]`
- Pluggable ranking (Strategy pattern): `TfIdfScorer`, `Bm25Scorer`
- OR (`any`) and AND (`--all`) queries, top-K results with `std::partial_sort`
- Recursive directory indexing with `std::filesystem`
- Binary index persistence (custom `MSI1` format) — index once, query many times
- Unit tests, including save → load round-trip

## Design
```
Tokenizer        text → tokens
InvertedIndex    documents + postings lists, save()/load()
Scorer           abstract base class
 ├─ TfIdfScorer
 └─ Bm25Scorer
SearchEngine     combines index + scorer, returns ranked results
```

| STL | Used for |
|---|---|
| `unordered_map<string, vector<Posting>>` | the inverted index |
| `unordered_set<string>` | stop words, duplicate query terms |
| `std::partial_sort` | top-K without sorting every result |
| `std::filesystem` | recursive directory walk |
| `std::unique_ptr<Scorer>` | owning, swappable ranking strategy |

## Build & run
```bash
cmake -S . -B build
cmake --build build
./build/minisearch_tests

./build/minisearch index data index.bin
./build/minisearch query index.bin --bm25 -k 5
search> smart pointers memory
  1. 3.4227  data/raii.txt
```

Options: `--bm25` (default) | `--tfidf`, `--all` (every term must match), `-k N`.

## BM25 formula
```
score(D, q) = Σ IDF(t) · tf(t,D)·(k1+1) / (tf(t,D) + k1·(1 − b + b·|D|/avgdl))
IDF(t)      = ln(1 + (N − df + 0.5) / (df + 0.5))        k1 = 1.2, b = 0.75
```

## Concepts used
OOP (abstract classes, virtual functions, Strategy pattern), STL containers and algorithms,
function templates, binary file I/O and serialization, `std::filesystem`, smart pointers, exceptions.
