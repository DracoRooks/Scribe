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

        TokenSequence getCodePoints(
            const std::string& str
        );
        PairToWordsHeap initPairFrequencyHeap(
            const WordCounts& wordCounts,
            std::unordered_map<Pair, int, PairHash>& pairVersions
        );
        void doMerge(
            WordCounts& wordCounts,
            const PairToWords& pairToWords,
            std::unordered_map<Pair, std::pair<Count, WordIdx>, PairHash>& newEntries,
            const int newToken
        );

    public:
        BytePairEncoder();
        ~BytePairEncoder() = default;

        void train(const std::vector<std::string>& filenames, int cycles, bool verbose);
        std::vector<Token> encode(const std::string& data);
        std::string decode(const TokenSequence& tokens);

        int getVocabSize() { return vocab.size(); }
    };
}
