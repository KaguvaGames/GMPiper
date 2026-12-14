// Spanish: the spelling gives the pronunciation, so this is rules only (Spain: theta and "ll"; Latin America: seseo, yeismo)
#include "pp_text.h"

#include <algorithm>
#include <unordered_set>

namespace gpp
{
    namespace
    {
        using Words = std::vector<std::u32string>;

        bool strong(char32_t c) { return c == U'a' || c == U'e' || c == U'o' || c == 0xE1 || c == 0xE9 || c == 0xF3; }
        bool accented(char32_t c) { return c == 0xE1 || c == 0xE9 || c == 0xED || c == 0xF3 || c == 0xFA; }
        bool weak(char32_t c) { return c == U'i' || c == U'u' || c == 0xFC; } // without an accent
        bool vowel(char32_t c) { return strong(c) || weak(c) || c == 0xED || c == 0xFA; }
        char32_t plain(char32_t c)
        {
            switch (c)
            {
            case 0xE1: return U'a';
            case 0xE9: return U'e';
            case 0xED: return U'i';
            case 0xF3: return U'o';
            case 0xFA:
            case 0xFC: return U'u';
            default: return c;
            }
        }

        const char32_t* const kLetters[26] = {U"a", U"be", U"ce", U"de", U"e", U"efe", U"ge", U"hache", U"i", U"jota", U"ca", U"ele", U"eme", U"ene", U"o", U"pe", U"cu",
                                             U"erre", U"ese", U"te", U"u", U"uve", U"uve doble", U"equis", U"i griega", U"zeta"};
        const char32_t* const kLettersLatin[26] = {U"a", U"be", U"ce", U"de", U"e", U"efe", U"ge", U"hache", U"i", U"jota", U"ca", U"ele", U"eme", U"ene", U"o", U"pe", U"cu",
                                                  U"erre", U"ese", U"te", U"u", U"ve", U"doble ve", U"equis", U"ye", U"zeta"};

        // ---- numbers -----------------------------------------------------------------------------------------------------
        enum class Gender { Masculine, Feminine, Alone };

        const char32_t* const kSmall[] = {U"cero", U"uno", U"dos", U"tres", U"cuatro", U"cinco", U"seis", U"siete", U"ocho", U"nueve", U"diez", U"once", U"doce", U"trece", U"catorce",
                                          U"quince", U"dieciséis", U"diecisiete", U"dieciocho", U"diecinueve", U"veinte", U"veintiuno", U"veintidós", U"veintitrés",
                                          U"veinticuatro", U"veinticinco", U"veintiséis", U"veintisiete", U"veintiocho", U"veintinueve"};
        const char32_t* const kTens[] = {U"", U"", U"", U"treinta", U"cuarenta", U"cincuenta", U"sesenta", U"setenta", U"ochenta", U"noventa"};
        const char32_t* const kHundreds[] = {U"", U"ciento", U"doscient", U"trescient", U"cuatrocient", U"quinient", U"seiscient", U"setecient", U"ochocient", U"novecient"};

        void below_hundred(Words& o, int n, Gender g)
        {
            if (n == 1) o.emplace_back(g == Gender::Alone ? U"uno" : g == Gender::Feminine ? U"una" : U"un");
            else if (n == 21) o.emplace_back(g == Gender::Alone ? U"veintiuno" : g == Gender::Feminine ? U"veintiuna" : U"veintiún");
            else if (n < 30) o.emplace_back(kSmall[n]);
            else
            {
                o.emplace_back(kTens[n / 10]);
                if (n % 10)
                {
                    o.emplace_back(U"y");
                    below_hundred(o, n % 10, g);
                }
            }
        }

        void below_thousand(Words& o, int n, Gender g)
        {
            if (n == 100)
            {
                o.emplace_back(U"cien");
                return;
            }
            if (n >= 100)
            {
                std::u32string h = kHundreds[n / 100];
                if (n >= 200) h += g == Gender::Feminine ? U"as" : U"os";
                o.push_back(std::move(h));
                n %= 100;
                if (!n) return;
            }
            below_hundred(o, n, g);
        }

        Words digit_by_digit(const std::u32string& d)
        {
            Words o;
            for (char32_t c : d)
                if (is_digit(c)) o.emplace_back(kSmall[c - U'0']);
            return o;
        }

        Words cardinal(std::u32string d, Gender g)
        {
            while (d.size() > 1 && d[0] == U'0') d.erase(0, 1);
            if (d.size() > 15) return digit_by_digit(d);
            long long v = 0;
            for (char32_t c : d) v = v * 10 + static_cast<long long>(c - U'0');
            Words o;
            if (v == 0) return {U"cero"};
            const auto block = [&o](long long n, Gender gg) { // < 1 000 000
                if (n >= 1000)
                {
                    if (n / 1000 > 1) below_thousand(o, static_cast<int>(n / 1000), gg == Gender::Feminine ? gg : Gender::Masculine);
                    o.emplace_back(U"mil");
                }
                if (n % 1000) below_thousand(o, static_cast<int>(n % 1000), gg);
            };
            const long long billions = v / 1000000000000LL, millions = v / 1000000 % 1000000, rest = v % 1000000;
            if (billions)
            {
                block(billions, Gender::Masculine);
                o.emplace_back(billions == 1 ? U"billón" : U"billones");
            }
            if (millions)
            {
                block(millions, Gender::Masculine);
                o.emplace_back(millions == 1 ? U"millón" : U"millones");
            }
            if (rest) block(rest, g);
            return o;
        }

        // =============================================================================================================
        class Spanish final : public Language
        {
        public:
            explicit Spanish(bool spain) : spain_(spain) {}

            char32_t decimal_mark() const override { return U','; }
            bool keeps_apostrophe() const override { return false; }
            bool is_ordinal_suffix(const std::u32string& s) const override { return s == U"º" || s == U"ª" || s == U"er" || s == U"ro" || s == U"ra" || s == U"do" || s == U"da"; }
            bool knows(const std::u32string&) const override { return false; }

            std::vector<std::u32string> number(const std::u32string& digits, const std::u32string& next, char32_t) const override
            {
                const std::size_t dot = digits.find(U'.');
                const std::u32string whole = digits.substr(0, dot);
                if (dot == std::u32string::npos)
                {
                    if (whole.size() > 1 && whole[0] == U'0') return digit_by_digit(whole);
                    return cardinal(whole, gender(next));
                }
                Words o = cardinal(whole, Gender::Alone);
                o.emplace_back(spain_ ? U"coma" : U"punto");
                const std::u32string f = digits.substr(dot + 1);
                const Words w = f.size() <= 2 && f[0] != U'0' ? cardinal(f, Gender::Alone) : digit_by_digit(f);
                o.insert(o.end(), w.begin(), w.end());
                return o;
            }

            std::vector<std::u32string> ordinal(const std::u32string& digits) const override
            {
                static const char32_t* const kOrdinal[] = {U"", U"primero", U"segundo", U"tercero", U"cuarto", U"quinto", U"sexto", U"séptimo", U"octavo", U"noveno", U"décimo"};
                if (digits.size() <= 2)
                {
                    const int n = std::stoi(encode(digits));
                    if (n >= 1 && n <= 10) return {kOrdinal[n]};
                }
                return cardinal(digits, Gender::Alone);
            }

            std::vector<std::u32string> symbol(char32_t c) const override
            {
                switch (c)
                {
                case U'&': return {U"y"};
                case U'+': return {U"más"};
                case U'=': return {U"igual", U"a"};
                case U'%': return {U"por", U"ciento"};
                case U'@': return {U"arroba"};
                case U'#': return {U"número"};
                case U'/': return {U"barra"};
                case 0xB0: return {U"grados"};
                case 0x2212: return {U"menos"};
                case 0xD7: return {U"por"};
                case 0xF7: return {U"entre"};
                case 0xBD: return {U"medio"};
                case 0xBC: return {U"un", U"cuarto"};
                case 0xBE: return {U"tres", U"cuartos"};
                case U'$': return {spain_ ? U"dólares" : U"pesos"};
                case 0x20AC: return {U"euros"};
                default: return {};
                }
            }

            std::vector<std::u32string> money(const std::u32string& whole, const std::u32string& cents, char32_t sign) const override
            {
                const bool one = whole == U"1";
                Words o = cardinal(whole, sign == 0xA3 ? Gender::Feminine : Gender::Masculine);
                o.emplace_back(sign == U'$' ? (spain_ ? (one ? U"dólar" : U"dólares") : (one ? U"peso" : U"pesos"))
                               : sign == 0x20AC ? (one ? U"euro" : U"euros")
                               : sign == 0xA3   ? (one ? U"libra" : U"libras")
                                                : (one ? U"yen" : U"yenes"));
                if (!cents.empty() && cents != U"00")
                {
                    o.emplace_back(U"con");
                    const Words f = cardinal(cents.size() == 1 ? cents + U"0" : cents, Gender::Alone);
                    o.insert(o.end(), f.begin(), f.end());
                }
                return o;
            }

            std::vector<std::u32string> time(int h, int m) const override
            {
                Words o;
                below_hundred(o, h, Gender::Feminine);
                if (h == 0) o = {U"cero"};
                if (m == 0) o.emplace_back(U"en punto");
                else
                {
                    o.emplace_back(U"y");
                    if (m == 15) o.emplace_back(U"cuarto");
                    else if (m == 30) o.emplace_back(U"media");
                    else below_hundred(o, m, Gender::Alone);
                }
                if (m == 0) o = split(o);
                return o;
            }

            std::vector<std::u32string> unit(const std::u32string& u, bool one) const override
            {
                static const struct { const char32_t* u; const char32_t* s; const char32_t* p; } kUnits[] = {
                    {U"km", U"kilómetro", U"kilómetros"}, {U"cm", U"centímetro", U"centímetros"}, {U"mm", U"milímetro", U"milímetros"}, {U"m", U"metro", U"metros"},
                    {U"kg", U"kilo", U"kilos"}, {U"g", U"gramo", U"gramos"}, {U"mg", U"miligramo", U"miligramos"}, {U"l", U"litro", U"litros"}, {U"ml", U"mililitro", U"mililitros"},
                    {U"s", U"segundo", U"segundos"}, {U"ms", U"milisegundo", U"milisegundos"}, {U"min", U"minuto", U"minutos"}, {U"h", U"hora", U"horas"},
                    {U"MB", U"megabyte", U"megabytes"}, {U"GB", U"gigabyte", U"gigabytes"}};
                for (const auto& k : kUnits)
                    if (u == k.u) return {one ? k.s : k.p};
                if (u == U"km/h") return {one ? U"kilómetro" : U"kilómetros", U"por", U"hora"};
                if (u == U"m/s") return {one ? U"metro" : U"metros", U"por", U"segundo"};
                return {};
            }

            std::u32string abbreviation(const std::u32string& w) const override
            {
                static const std::unordered_map<std::string, const char32_t*> t = {
                    {"sr", U"señor"}, {"sra", U"señora"}, {"srta", U"señorita"}, {"sres", U"señores"}, {"dr", U"doctor"}, {"dra", U"doctora"}, {"ud", U"usted"}, {"uds", U"ustedes"},
                    {"etc", U"etcétera"}, {"prof", U"profesor"}, {"av", U"avenida"}, {"cap", U"capítulo"}, {"nº", U"número"}, {"pag", U"página"}, {"gral", U"general"}};
                const auto it = t.find(encode(w));
                return it == t.end() ? std::u32string() : std::u32string(it->second);
            }

            void speak(const std::vector<SpokenWord>& words, const UserDictionary* user, Sentence& out) const override
            {
                struct Item
                {
                    std::u32string w; // spelling, lower case
                    std::u32string ipa;
                    int level = 1;
                    std::int32_t word = -1;
                    char32_t after = 0;
                };
                std::vector<Item> items;
                for (const SpokenWord& s : words)
                {
                    Item it;
                    it.word = s.word;
                    it.after = s.after;
                    it.w = lower(s.written);
                    it.ipa = s.raw;
                    if (it.ipa.empty() && user)
                    {
                        const auto f = user->find(encode(it.w));
                        if (f != user->end()) it.ipa = f->second;
                    }
                    const bool letters = it.ipa.empty() && ((s.caps && it.w.size() <= 4 && !syllabic(it.w)) || (it.w.size() == 1 && !among(it.w[0])));
                    if (letters)
                    {
                        const std::size_t first = items.size();
                        for (char32_t c : it.w)
                            if (c >= U'a' && c <= U'z')
                                for (std::u32string& n : split({(spain_ ? kLetters : kLettersLatin)[c - U'a']}))
                                {
                                    Item l;
                                    l.w = std::move(n);
                                    l.word = s.word;
                                    l.level = 2;
                                    items.push_back(std::move(l));
                                }
                        if (items.size() > first)
                        {
                            items.back().after = s.after;
                            items.back().level = 1;
                        }
                        continue;
                    }
                    if (it.ipa.empty()) it.level = level_of(it.w);
                    items.push_back(std::move(it));
                }
                std::size_t from = 0;
                for (std::size_t i = 0; i < items.size(); ++i)
                {
                    if (i + 1 < items.size() && !items[i].after) continue;
                    bool any = false;
                    for (std::size_t k = from; k <= i; ++k) any = any || items[k].level == 1;
                    if (!any) items[i].level = 1;
                    from = i + 1;
                }
                for (std::size_t i = 0; i < items.size(); ++i)
                {
                    Item& it = items[i];
                    // b, d, g are stops after a pause or a nasal, softer otherwise
                    const bool pause = i == 0 || items[i - 1].after != 0;
                    const char32_t previous = pause ? 0 : (out.phones.empty() ? 0 : out.phones.back());
                    const char32_t next = it.after || i + 1 >= items.size() || items[i + 1].w.empty() ? 0 : items[i + 1].w[0];
                    if (it.ipa.empty()) it.ipa = ipa(it.w, it.level, previous, next);
                    if (it.ipa.empty()) continue;
                    if (!out.phones.empty())
                    {
                        out.phones.push_back(U' ');
                        out.word.push_back(-1);
                    }
                    for (char32_t c : it.ipa)
                    {
                        out.phones.push_back(c);
                        out.word.push_back(it.word);
                    }
                    if (it.after && i + 1 < items.size())
                    {
                        out.phones.push_back(it.after);
                        out.word.push_back(-1);
                    }
                }
            }

        private:
            static Words split(const Words& in)
            {
                Words o;
                for (const std::u32string& s : in)
                {
                    std::size_t b = 0;
                    while (b <= s.size())
                    {
                        const std::size_t e = std::min(s.find(U' ', b), s.size());
                        if (e > b) o.push_back(s.substr(b, e - b));
                        b = e + 1;
                    }
                }
                return o;
            }

            static bool among(char32_t c) { return c == U'a' || c == U'e' || c == U'o' || c == U'u' || c == U'y' || c == 0xF3 || c == 0xE1; }

            static bool syllabic(const std::u32string& w)
            {
                for (char32_t c : w)
                    if (vowel(c)) return true;
                return false;
            }

            static Gender gender(const std::u32string& next)
            {
                if (next.empty()) return Gender::Alone;
                static const std::unordered_set<std::string> kNot = {"y", "o", "a", "de", "en", "por", "para", "con", "que", "es", "son", "más", "menos", "año", "el", "la", "los", "las"};
                if (kNot.count(encode(next))) return Gender::Alone;
                const char32_t last = next.back(), before = next.size() > 1 ? next[next.size() - 2] : 0;
                if (last == U'a' || (last == U's' && before == U'a')) return next.size() > 3 && next.compare(next.size() - 2, 2, U"ma") == 0 ? Gender::Masculine : Gender::Feminine;
                if (next.size() > 3 && (next.compare(next.size() - 2, 2, U"ad") == 0 || (next.size() > 4 && next.compare(next.size() - 4, 4, U"ades") == 0) || next.compare(next.size() - 3, 3, U"ión") == 0 || (next.size() > 5 && next.compare(next.size() - 5, 5, U"iones") == 0)))
                    return Gender::Feminine;
                return Gender::Masculine;
            }

            // 0: articles, pronouns, prepositions. 2: two-syllable function words
            static int level_of(const std::u32string& w)
            {
                static const std::unordered_set<std::string> kNone = {"el", "la", "los", "las", "lo", "le", "les", "me", "te", "se", "nos", "os", "de", "del", "al", "a", "en", "con", "por",
                                                                      "y", "e", "o", "u", "que", "mi", "mis", "tu", "tus", "su", "sus", "un", "si", "ni", "sin"};
                static const std::unordered_set<std::string> kHalf = {"una", "unos", "unas", "para", "pero", "como", "cuando", "donde", "porque", "sobre", "desde", "hasta", "entre", "aunque",
                                                                      "nuestro", "nuestra", "nuestros", "nuestras", "este", "esta", "estos", "estas", "ese", "esa", "esos", "esas", "cada"};
                const std::string s = encode(w);
                return kNone.count(s) ? 0 : kHalf.count(s) ? 2 : 1;
            }

            // Which letter carries the stress. npos: none
            static std::size_t stressed(const std::u32string& w)
            {
                for (std::size_t i = 0; i < w.size(); ++i)
                    if (accented(w[i])) return i;
                // the vowel that makes each syllable
                std::vector<std::size_t> peaks;
                for (std::size_t i = 0; i < w.size(); ++i)
                {
                    if (!is_vowel(w, i)) continue;
                    if (strong(w[i]))
                    {
                        peaks.push_back(i);
                        continue;
                    }
                    // i, u: a glide beside a strong vowel; of two weak ones the second is the peak
                    const bool next = i + 1 < w.size() && is_vowel(w, i + 1), before = i > 0 && is_vowel(w, i - 1);
                    if (next || (before && strong(w[i - 1]))) continue;
                    peaks.push_back(i);
                }
                if (peaks.empty()) return std::u32string::npos;
                if (peaks.size() > 1 && w.back() == U'y' && peaks.back() == w.size() - 1) return peaks[peaks.size() - 2]; // whisky, Jenny
                const char32_t last = w.back();
                const bool open = vowel(last) || last == U'n' || last == U's';
                if (peaks.size() == 1) return peaks[0];
                return open ? peaks[peaks.size() - 2] : peaks.back();
            }

            // a letter that sounds as a vowel: not the u of que, gui; y at the end counts as i
            static bool is_vowel(const std::u32string& w, std::size_t i)
            {
                if (w[i] == U'y') return i + 1 == w.size() && i > 0;
                if (!vowel(w[i])) return false;
                if (w[i] == U'u' && i > 0 && i + 1 < w.size())
                {
                    const char32_t n = plain(w[i + 1]);
                    if (w[i - 1] == U'q') return false;
                    if (w[i - 1] == U'g' && (n == U'e' || n == U'i')) return false;
                }
                return true;
            }

            std::u32string ipa(const std::u32string& w, int level, char32_t previous, char32_t next_word) const
            {
                std::u32string o;
                const std::size_t n = w.size();
                if (w == U"y") return previous ? U"i" : U"i";
                const std::size_t peak = stressed(w);
                bool soft = previous != 0 && previous != U'n' && previous != U'm' && previous != 0x14B; // b d g after a vowel
                const auto after_nasal = [&o] { return !o.empty() && (o.back() == U'n' || o.back() == U'm' || o.back() == 0x14B || o.back() == 0x272); };
                const auto lax = [&] { return o.empty() ? soft : !after_nasal(); };
                for (std::size_t i = 0; i < n; ++i)
                {
                    const char32_t c = w[i], d = i + 1 < n ? w[i + 1] : 0, p = plain(d);
                    const bool front = p == U'e' || p == U'i';
                    if (is_vowel(w, i))
                    {
                        const bool here = i == peak;
                        const char32_t v = c == U'y' ? U'i' : plain(c);
                        const bool v_next = i + 1 < n && is_vowel(w, i + 1), v_before = i > 0 && is_vowel(w, i - 1);
                        if ((v == U'i' || v == U'u') && !here && !accented(c))
                        {
                            // falling diphthong (ai, ei, au...): the second part of one vowel
                            if (v_before && strong(w[i - 1]) && !v_next) o.push_back(v == U'i' ? 0x26A : 0x28A);
                            else if (v_next)
                            {
                                if (v == U'i' && (i == 0 || (i == 1 && w[0] == U'h'))) o.push_back(0x29D); // hielo
                                else if (v == U'u' && i == 1 && w[0] == U'h') o += U"w"; // hueso
                                else o.push_back(v == U'i' ? U'j' : U'w');
                            }
                            else o.push_back(v);
                            continue;
                        }
                        if (here && level == 1) o.push_back(0x2C8);
                        else if (here && level == 2) o.push_back(0x2CC);
                        // the open e of "bien", "guerra"
                        const bool open_e = v == U'e' && ((d == U'r' && i + 2 < n && w[i + 2] == U'r') || (here && i > 0 && w[i - 1] == U'i' && d == U'n' && (i + 2 >= n || !vowel(w[i + 2]))));
                        o.push_back(open_e ? 0x25B : v);
                        if (v == U'i' && v_next) o.push_back(0x2B2); // dia
                        continue;
                    }
                    switch (c)
                    {
                    case U'b':
                    case U'v': o.push_back(lax() ? 0x3B2 : U'b'); break;
                    case U'c':
                        if (d == U'h') { o += U"tʃ"; ++i; }
                        else if (d == U'c' && i + 2 < n && (plain(w[i + 2]) == U'e' || plain(w[i + 2]) == U'i')) o.push_back(U'k');
                        else if (front) o.push_back(spain_ ? 0x3B8 : U's');
                        else o.push_back(U'k');
                        break;
                    case U'd':
                    {
                        const bool after_l = !o.empty() ? o.back() == U'l' : previous == U'l';
                        o.push_back(lax() && !after_l ? 0xF0 : U'd');
                        break;
                    }
                    case U'f': o.push_back(U'f'); break;
                    case U'g':
                        if (front) o.push_back(U'x');
                        else o.push_back(lax() ? 0x263 : 0x261);
                        break; // the silent u of gue, gui is skipped below
                    case U'h': break;
                    case U'j': o.push_back(U'x'); break;
                    case U'k': o.push_back(U'k'); break;
                    case U'l':
                        if (d == U'l') { o.push_back(spain_ ? 0x28E : 0x29D); ++i; }
                        else o.push_back(U'l');
                        break;
                    case U'm': o.push_back(U'm'); break;
                    case U'n':
                    {
                        const char32_t f = d ? d : next_word;
                        if (f == U'g' || f == U'k' || f == U'q' || f == U'j' || (f == U'c' && i + 2 < n && w[i + 2] != U'h' && plain(w[i + 2]) != U'e' && plain(w[i + 2]) != U'i')) o.push_back(0x14B);
                        else if (d && (f == U'v' || f == U'b' || f == U'p')) o.push_back(U'm');
                        else o.push_back(U'n');
                        break;
                    }
                    case 0xF1: o.push_back(0x272); break;
                    case U'p':
                        if (i == 0 && d == U's') break; // psicologo
                        o.push_back(U'p');
                        break;
                    case U'q': o.push_back(U'k'); break;
                    case U'r':
                        if (d == U'r') { o.push_back(U'r'); ++i; }
                        else if (i == 0 || w[i - 1] == U'n' || w[i - 1] == U'l' || w[i - 1] == U's') o.push_back(U'r');
                        else o.push_back(0x27E);
                        break;
                    case U's':
                        if (d == U'h') { o += U"ʃ"; ++i; } // show
                        else o.push_back(U's');
                        break;
                    case U't': o.push_back(U't'); break;
                    case U'u': break; // the silent one of que, gui
                    case U'w': o.push_back(i > 0 && !d && vowel(w[i - 1]) ? 0x28A : U'w'); break; // show
                    case U'x':
                        if (i == 0) o.push_back(U's');
                        else if (w == U"méxico" || w == U"mexicano" || w == U"mexicana" || w == U"mexicanos" || w == U"mexicanas" || w == U"texas" || w == U"oaxaca") o.push_back(U'x');
                        else o += U"ks";
                        break;
                    case U'y': o.push_back(0x29D); break;
                    case U'z': o.push_back(spain_ ? 0x3B8 : U's'); break;
                    case 0xE7: o.push_back(U's'); break;
                    default: break;
                    }
                }
                // long words have a second, lighter stress at their start: "cocodrilo"
                const std::size_t main = o.find(static_cast<char32_t>(0x2C8));
                if (main != std::u32string::npos)
                {
                    const auto full = [](char32_t c) { return c == U'a' || c == U'e' || c == U'i' || c == U'o' || c == U'u' || c == 0x25B; };
                    const auto first = std::find_if(o.begin(), o.begin() + static_cast<std::ptrdiff_t>(main), full);
                    if (std::count_if(first, o.begin() + static_cast<std::ptrdiff_t>(main), full) >= 2) o.insert(first, static_cast<char32_t>(0x2CC));
                }
                return o;
            }

            bool spain_;
        };
    }

    const Language& spanish(Accent a)
    {
        static const Spanish spain(true), latin(false);
        return a == Accent::SpanishES ? spain : latin;
    }
}
