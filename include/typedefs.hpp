#pragma once

#include <unordered_map>
#include <vector>
#include <queue>
#include <unordered_set>

namespace Scribe {
    struct PairHash {
        inline size_t operator()(const std::pair<int, int>& v) const {
            return v.first * 49999 + v.second;
        }
    };

    using Count = int;
    using Token = int;
    using Pair = std::pair<Token, Token>;
    using TokenSequence = std::vector<Token>;
    using WordIdx = std::unordered_set<int>;
    using PairCounts = std::unordered_map<Pair, Count, PairHash>;
    using WordCounts = std::vector<std::pair<TokenSequence, Count>>;

    struct PairToWords {
        Pair pair;
        Count count;
        WordIdx wordIdx;
        int version;

        PairToWords() = default;
        PairToWords(const Pair p, const Count c, const WordIdx idx, int v): pair(p), count(c), wordIdx(idx), version(v) {}
    };

    struct PairCompare{
        inline bool operator()(const PairToWords& a, const PairToWords& b) {
            return a.count < b.count;
        }
    };
    using PairToWordsHeap = std::priority_queue<
        PairToWords,
        std::vector<PairToWords>,
        PairCompare
    >;
}
