#include "../include/byte_pair_encoder.hpp"

#include <string>
#include <unordered_map>
#include <vector>
#include <iostream>
#include <unordered_set>
#include <fmt/format.h>

#include "../include/typedefs.hpp"
#include "../include/word_extracter.hpp"

Scribe::BytePairEncoder::BytePairEncoder() {
    for (int i = 0; i < 256; i++) {
        const char ch = static_cast<char>(i);

        vocab[i] = { ch };
        utf8Lookup[ch] = i;
    }
}

Scribe::TokenSequence Scribe::BytePairEncoder::getCodePoints(const std::string& str) {
    int len = str.length();
    int i;

    TokenSequence codepoints(len);

    for (i = 0; i < len; i++) {
        codepoints[i] = utf8Lookup[str[i]];
    }

    return codepoints;
}

Scribe::PairToWordsHeap Scribe::BytePairEncoder::initPairFrequencyHeap(
    const WordCounts& wordCounts,
    std::unordered_map<Pair, int, PairHash>& pairVersions
) {
    PairToWordsHeap pairHeap;
    PairCounts pairCounts;
    std::unordered_map<Pair, WordIdx, PairHash> wordsToUpdate;

    int i = 0;
    for (i = 0; i < wordCounts.size(); i++) {
        const TokenSequence& word = wordCounts[i].first;
        const Count& count = wordCounts[i].second;

        int len = word.size();
        if (len < 2) continue;

        int j = 1;
        while (j < len) {
            Pair pair = { word[j - 1], word[j] };
            pairCounts[pair] += count;
            wordsToUpdate[pair].emplace(i);

            j++;
        }
    }

    pairVersions.reserve(pairCounts.size());
    for (const auto& [pair, count] : pairCounts) {
        pairHeap.emplace(PairToWords(pair, count, wordsToUpdate[pair], 1));
        pairVersions[pair] = 1;
    }

    return pairHeap;
}

void Scribe::BytePairEncoder::doMerge(
    WordCounts& wordCounts,
    const PairToWords& pairToWords,
    std::unordered_map<Pair, std::pair<Count, WordIdx>, PairHash>& newEnteries,
    const int newToken
) {
    const Pair& pairToMerge = pairToWords.pair;
    const WordIdx& wordIdx = pairToWords.wordIdx;

    for (const auto idx : wordIdx) {
        TokenSequence& word = wordCounts[idx].first;
        int len = word.size();
        int read_idx = 0, write_idx = 0;

        while (read_idx < len) {
            if (read_idx + 1 < len && word[read_idx] == pairToMerge.first && word[read_idx + 1] == pairToMerge.second) {
                word[read_idx] = newToken;
                word[write_idx] = std::move(word[read_idx]);

                if (write_idx - 1 >= 0) {
                    newEnteries[{ word[write_idx - 1], newToken }].first += wordCounts[idx].second;
                    newEnteries[{ word[write_idx - 1], newToken }].second.emplace(idx);
                }
                if (read_idx + 2 < len) {
                    newEnteries[{ newToken, word[read_idx + 2] }].first += wordCounts[idx].second;
                    newEnteries[{ newToken, word[read_idx + 2] }].second.emplace(idx);
                }

                write_idx++;
                read_idx += 2;
            } else {
                if (write_idx != read_idx) {
                    word[write_idx] = std::move(word[read_idx]);
                }
                write_idx++;
                read_idx++;
            }
        }
        word.resize(write_idx);
    }
}

void Scribe::BytePairEncoder::train(
    const std::vector<std::string>& filenames,
    int cycles,
    bool verbose
) {
    WordExtracter extracter;
    WordCounts wordCounts;

    for (const auto& filename : filenames) {
        for (const auto& [word, count] : extracter.wordify(filename)) {
            if (word.empty()) continue;

            const TokenSequence initialTokens = getCodePoints(word);
            wordCounts.emplace_back(std::move(initialTokens), count);
        }
    }

    PairToWordsHeap pairHeap;
    std::unordered_map<Pair, int, PairHash> pairVersions;
    pairHeap = initPairFrequencyHeap(wordCounts, pairVersions);

    std::unordered_map<Pair, std::pair<Count, WordIdx>, PairHash> newEnteries;
    PairToWords pairToWords;
    for (int i = 0; i < cycles; i++) {
        if (pairHeap.empty()) {
            std::cerr << "\n\n[INFO]::BYTE_PAIR_ENCODER::CYCLES: Max possible vocab size reached, ";
            std::cerr << "{Cycles: " << cycles << "} is too high for the provided dataset.";
            std::cerr << "\nFinishing gracefully at cycle: " << i << "." << std::endl;
            break;
        }
        pairToWords = pairHeap.top();
        pairHeap.pop();

        if (pairVersions[pairToWords.pair] > pairToWords.version) continue;

        int newToken = i + 256;
        newEnteries.clear();
        doMerge(wordCounts, pairToWords, newEnteries, newToken);
        for (auto& [pair, count_and_idx] : newEnteries) {
            pairHeap.emplace(
                std::move(pair),
                count_and_idx.first,
                std::move(count_and_idx.second),
                ++pairVersions[pair]
            );
        }

        mergeForest.emplace_back(pairToWords.pair, newToken);
        vocab[newToken] = vocab[pairToWords.pair.first] + vocab[pairToWords.pair.second];

        if (!verbose) continue;
        std::string w1 = vocab[pairToWords.pair.first];
        std::string w2 = vocab[pairToWords.pair.second];
        std::string w3 = w1 + w2;
        std::clog << fmt::format("[INFO]::NEW_TOKEN_{:<6}: Merged Pair {{{:^6}, {:^6}}} : {{{:^15}, {:^15}}} -> {:<40}", newToken, pairToWords.pair.first, pairToWords.pair.second, w1, w2, w3) << std::endl;
    }
}

std::vector<Scribe::Token> Scribe::BytePairEncoder::encode(const std::string& data) {
    TokenSequence codepoints = getCodePoints(data);
    int len = codepoints.size();
    int read_idx, write_idx;

    for (const auto& [pair, token] : mergeForest) {
        read_idx = 0;
        write_idx = 0;

        while (read_idx < len) {
            if (read_idx + 1 < len && codepoints[read_idx] == pair.first && codepoints[read_idx + 1] == pair.second) {
                codepoints[read_idx] = token;
                codepoints[write_idx++] = std::move(codepoints[read_idx]);

                read_idx += 2;
            } else {
                if (write_idx != read_idx) {
                        codepoints[write_idx] = std::move(codepoints[read_idx]);
                }
                write_idx++;
                read_idx++;
            }
        }
        len = write_idx;
    }
    codepoints.resize(write_idx);

    return codepoints;
}

std::string Scribe::BytePairEncoder::decode(const TokenSequence& tokens) {
    std::string decodedData;

    for (const Token token : tokens) {
        decodedData += vocab[token];
    }

    return decodedData;
}
