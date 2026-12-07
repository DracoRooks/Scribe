#include "../include/byte_pair_encoder.hpp"

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>

int main(int argc, char** argv) {
    std::vector<std::string> args(argc);
    std::vector<std::string> files;
    int cycles = 10;
    bool verbosity = true;
    bool ranked = false;

    for (int i = 0; i < argc; i++) {
        args[i] = argv[i];
    }

    for (int i = 0; i < argc; i++) {
        if (i == 0) std::cout << "Running program " << args[0] << "...\n\n";
        else if (args[i] == "-v" || args[i] == "--verbose") verbosity = true;
        else if (args[i] == "--file" && i < argc - 1) {
            int last = 0, next = 0;
            i++;

            while ((next = args[i].find(',', last)) != std::string::npos) {
                files.emplace_back(args[i].substr(last, next - last));
                last = next + 1;
            }
            files.emplace_back(args[i].substr(last, next - last));
        } else if (args[i] == "--cycles" && i < argc - 1) cycles = std::stoi(args[++i]);
        else if (args[i] == "--ranked") ranked = true;
        else std::cout << "Invalid argument at '" << args[i] << ".'" << std::endl;
    }
    if (files.empty()) {
        files.emplace_back("./test/testdata1.txt");
        files.emplace_back("./test/testdata2.txt");
    }

    std::cout << "Reading Files:" << std::endl;
    for (const auto& file : files) std::cout << "Reading: " << file << std::endl;
    std::cout << "\nTokenizer Parameters:";
    std::cout << "\nCycles: " << cycles;
    std::cout << "\nVerbose: " << (verbosity ? "True" : "False");
    std::cout << "\nRanked: " << (ranked ? "True" : "False") << std::endl;

    Scribe::BytePairEncoder BPE;
    BPE.train(files, cycles, ranked, verbosity);

    std::cout << "\nTrained BPE Vocab size: " << BPE.getVocabSize() << std::endl;

    for (const std::string& filename : files) {
        std::cout << "\nReading file: " << filename << std::endl;
        std::ifstream file_input(filename, std::ios::binary);
        if (!file_input.is_open()) {
            throw std::runtime_error("[ERROR]::COULD_NOT_OPEN_FILE: " + filename);
        }
        std::stringstream buffer;
        buffer << file_input.rdbuf();
        std::string filedata(buffer.str());

        std::string decoded_filedata = BPE.decode(BPE.encode(filedata));

        std::cout << "Original filesize: " << filedata.size() << ", Decoded filesize: " << decoded_filedata.size();
        std::cout << ", Exact match: ";
        if (decoded_filedata != filedata) std::cout << "False\n";
        else std::cout << "True\n";
    }
}
