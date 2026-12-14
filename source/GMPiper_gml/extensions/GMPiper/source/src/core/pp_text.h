// GMPiper: text in, phonemes out. English (American and British) and Spanish (Spain and Latin America), written for this
// extension: no espeak-ng code or data is used. See LICENSING.md.
// The phonemes are IPA symbols written the way Piper's voices were trained on: the stress mark stands right before the
// vowel ("həlˈoʊ"), punctuation stays in, words are separated by spaces.
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace gpp
{
    enum class Accent : std::int32_t
    {
        None = 0,      // no rules: only raw phonemes and the user's dictionary
        EnglishUS = 1, // espeak "en-us"
        EnglishGB = 2, // espeak "en" / "en-gb": the voices trained by Bryce Beattie (kristin, norman, ljspeech...)
        EnglishRP = 3, // espeak "en-gb-x-rp"
        SpanishES = 4, // espeak "es"
        SpanishLA = 5, // espeak "es-419"
        Letters = 6    // the voice was trained on letters ("phoneme_type": "text")
    };

    struct Word
    {
        std::string text;       // as written
        std::int32_t begin = 0; // characters of the original text, from 0
        std::int32_t end = 0;
    };

    struct Sentence
    {
        std::u32string phones;
        std::vector<std::int32_t> word; // for every phone: index into Script::words, or -1
        double pause = -1;              // seconds of silence after it; -1 = the default
    };

    struct Script
    {
        std::vector<Sentence> sentences;
        std::vector<Word> words;
        std::vector<std::string> unknown; // words without a pronunciation (Accent::None)
    };

    // The user's own pronunciations: written word (lower case) -> IPA
    using UserDictionary = std::unordered_map<std::string, std::u32string>;

    Script phonemize(std::string_view text, Accent accent, const UserDictionary* user);

    // ---- helpers shared by the languages ----
    std::u32string decode(std::string_view utf8);
    std::string encode(const std::u32string& s);
    std::string encode(char32_t c);
    char32_t lower(char32_t c);
    std::u32string lower(std::u32string s);
    bool is_letter(char32_t c);
    bool is_upper(char32_t c);
    inline bool is_digit(char32_t c) { return c >= U'0' && c <= U'9'; }
    inline bool is_space(char32_t c) { return c == U' ' || c == U'\t' || c == U'\n' || c == U'\r' || c == 0xA0 || c == 0x2009 || c == 0x202F || c == 0x3000; }

    // ---- what a language provides ----
    struct SpokenWord
    {
        std::u32string written; // lower case, or the original capitals for `caps`
        bool caps = false;      // ALL CAPITALS inside normal text
        std::int32_t word = -1; // Script::words
        std::u32string raw;     // [[raw phonemes]]: used as they are
        char32_t after = 0;     // , ; : . ! ? after the word (0 = none)
    };

    class Language
    {
    public:
        virtual ~Language() = default;
        // "42" "1,500" "3.5"...: the words of a number. next: the word that follows (lower case, may be empty)
        virtual std::vector<std::u32string> number(const std::u32string& digits, const std::u32string& next, char32_t before) const = 0;
        virtual std::vector<std::u32string> ordinal(const std::u32string& digits) const = 0;
        // $ % & + = ...; empty = silent
        virtual std::vector<std::u32string> symbol(char32_t c) const = 0;
        virtual std::vector<std::u32string> money(const std::u32string& whole, const std::u32string& cents, char32_t sign) const = 0;
        virtual std::vector<std::u32string> time(int hours, int minutes) const = 0;
        virtual std::vector<std::u32string> unit(const std::u32string& u, bool one) const = 0; // "km" -> kilometers; empty = not a unit
        virtual std::u32string abbreviation(const std::u32string& w) const = 0;               // "mr" -> "mister"; empty = none
        virtual char32_t decimal_mark() const = 0;
        virtual bool is_ordinal_suffix(const std::u32string& s) const = 0;
        virtual bool keeps_apostrophe() const = 0;
        virtual bool knows(const std::u32string& w) const = 0;
        // Adds the sentence's phones. words: what is spoken, in order
        virtual void speak(const std::vector<SpokenWord>& words, const UserDictionary* user, Sentence& out) const = 0;
    };

    const Language* language_of(Accent a);
    const Language& english(Accent a);
    const Language& spanish(Accent a);

    // pp_lts.cpp: CMUdict and the letter-to-sound model. Codes: 1..45 = vowel * 3 + stress + 1, 46.. = consonants
    bool dict_find(std::string_view word, std::vector<std::uint8_t>& phones);
    std::vector<std::uint8_t> letters_to_sound(std::string_view word);
}
