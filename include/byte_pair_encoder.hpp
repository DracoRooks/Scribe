#pragma once

#include <unordered_map>
#include <string>
#include <vector>
#include <cstdint>

#include "./typedefs.hpp"

namespace Scribe {
    class BytePairEncoder {
    private:
        std::unordered_map<Token, std::string> vocab;
        std::unordered_map<uint8_t, Token> utf8Lookup;
        std::vector<std::pair<Pair, Token>> mergeForest;

        std::vector<Token> getCodePoints(const std::string& str);
        Pair getMostFrequentPair(const WordCounts& wordCounts);
        Pair getBestRankedPair(const WordCounts& wordCounts);
        void doMerge(WordCounts& wordCounts, const Pair& pairToMerge, const int newToken);

    public:
        BytePairEncoder();
        ~BytePairEncoder() = default;

        void train(const std::vector<std::string>& filenames, int cycles, bool normalizedRanking, bool verbose);
        std::vector<Token> encode(const std::string& data);
        std::string decode(const std::vector<Token>& tokens);

        int getVocabSize() { return vocab.size(); }
    };
}
