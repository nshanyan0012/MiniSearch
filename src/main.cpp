// MiniSearch command-line tool.
//
//   minisearch index <directory> <index-file>      build and save an index
//   minisearch query <index-file> [--bm25|--tfidf] [--all] [-k N]
//                                                  read queries from stdin

#include "SearchEngine.hpp"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

int usage() {
    std::cerr << "usage:\n"
              << "  minisearch index <directory> <index-file>\n"
              << "  minisearch query <index-file> [--bm25|--tfidf] [--all] [-k N]\n";
    return 1;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 3) return usage();
    const std::string cmd = argv[1];

    try {
        if (cmd == "index" && argc == 4) {
            auto start = std::chrono::steady_clock::now();
            ms::InvertedIndex index;
            const auto files = index.addDirectory(argv[2]);
            index.save(argv[3]);
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                          std::chrono::steady_clock::now() - start).count();
            std::cout << "Indexed " << files << " files, " << index.termCount()
                      << " unique terms in " << ms << " ms\n";
            return 0;
        }

        if (cmd == "query") {
            std::string scorer = "bm25";
            ms::QueryMode mode = ms::QueryMode::Any;
            std::size_t topK = 10;
            for (int i = 3; i < argc; ++i) {
                const std::string arg = argv[i];
                if (arg == "--bm25") scorer = "bm25";
                else if (arg == "--tfidf") scorer = "tfidf";
                else if (arg == "--all") mode = ms::QueryMode::All;
                else if (arg == "-k" && i + 1 < argc) topK = std::stoul(argv[++i]);
                else return usage();
            }

            const auto index = ms::InvertedIndex::load(argv[2]);
            ms::SearchEngine engine(index, ms::makeScorer(scorer));
            std::cout << "Loaded " << index.documentCount() << " documents (" << engine.scorer().name()
                      << "). Type a query, empty line to quit.\n";

            std::string line;
            while (std::cout << "search> " && std::getline(std::cin, line) && !line.empty()) {
                const auto results = engine.search(line, topK, mode);
                if (results.empty()) std::cout << "  no results\n";
                for (std::size_t i = 0; i < results.size(); ++i)
                    std::cout << "  " << i + 1 << ". " << std::fixed << std::setprecision(4)
                              << results[i].score << "  " << results[i].name << '\n';
            }
            return 0;
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 2;
    }
    return usage();
}
