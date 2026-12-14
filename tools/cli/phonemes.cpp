// Prints the phonemes of every line of stdin: phonemes <1..6: gpp::Accent>
#include "core/pp_text.h"
#include <iostream>
#include <string>
int main(int argc, char** argv)
{
    const auto accent = static_cast<gpp::Accent>(argc > 1 ? std::stoi(argv[1]) : 1);
    const bool show = argc > 2;
    std::string line;
    while (std::getline(std::cin, line))
    {
        const gpp::Script s = gpp::phonemize(line, accent, nullptr);
        if (show) std::cout << line << "\n   ";
        bool first = true;
        for (const auto& x : s.sentences) { std::cout << (first ? "" : " ") << gpp::encode(x.phones); first = false; }
        std::cout << "\n";
    }
}
