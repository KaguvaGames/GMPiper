// English: CMUdict and the letter-to-sound model give ARPABET phones; this file turns them into the IPA the voices were
// trained on (American, British, Received Pronunciation), with weak forms, linking and homographs.
#include "pp_text.h"

#include <algorithm>
#include <array>
#include <mutex>
#include <unordered_set>

namespace gpp
{
    namespace
    {
        using Codes = std::vector<std::uint8_t>;
        using Words = std::vector<std::u32string>;

        const char* const kVowels[] = {"AA", "AE", "AH", "AO", "AW", "AY", "EH", "ER", "EY", "IH", "IY", "OW", "OY", "UH", "UW"};
        const char* const kConsonants[] = {"B", "CH", "D", "DH", "F", "G", "HH", "JH", "K", "L", "M", "N", "NG", "P", "R", "S", "SH", "T", "TH", "V", "W", "Y", "Z", "ZH"};
        enum V { AA, AE, AH, AO, AW, AY, EH, ER, EY, IH, IY, OW, OY, UH, UW };
        enum C { B = 46, CH, D, DH, F, G, HH, JH, K, L, M, N, NG, P, R, S, SH, T, TH, VV, W, Y, Z, ZH };

        bool vowel(std::uint8_t c) { return c >= 1 && c < 46; }
        int which(std::uint8_t c) { return (c - 1) / 3; }
        int stress(std::uint8_t c) { return (c - 1) % 3; }
        std::uint8_t make(int v, int s) { return static_cast<std::uint8_t>(1 + v * 3 + s); }
        std::uint8_t with_stress(std::uint8_t c, int s) { return vowel(c) ? make(which(c), s) : c; }

        Codes arpa(const char* text)
        {
            Codes out;
            std::string_view s(text);
            while (!s.empty())
            {
                const std::size_t e = std::min(s.find(' '), s.size());
                std::string_view p = s.substr(0, e);
                int st = -1;
                if (!p.empty() && p.back() >= '0' && p.back() <= '2')
                {
                    st = p.back() - '0';
                    p.remove_suffix(1);
                }
                if (st >= 0)
                {
                    for (int i = 0; i < 15; ++i)
                        if (p == kVowels[i]) out.push_back(make(i, st));
                }
                else
                {
                    for (int i = 0; i < 24; ++i)
                        if (p == kConsonants[i]) out.push_back(static_cast<std::uint8_t>(46 + i));
                }
                s.remove_prefix(std::min(e + 1, s.size()));
            }
            return out;
        }

        // ---- words that are spoken weakly inside a sentence -------------------------------------------------------------
        struct Weak
        {
            int level;        // 0 = no stress at all, 2 = secondary
            const char* codes; // another pronunciation than the dictionary's, or nullptr
        };

        const std::unordered_map<std::string, Weak>& weak_words()
        {
            static const std::unordered_map<std::string, Weak> t = {
                {"the", {0, "DH AH0"}}, {"a", {0, "AH0"}}, {"an", {0, "AH0 N"}}, {"and", {0, "AE1 N D"}}, {"of", {0, "AH1 V"}},
                {"to", {0, "T AH0"}}, {"in", {0, "IH1 N"}}, {"is", {0, nullptr}}, {"it", {0, nullptr}}, {"that", {0, "DH AE1 T"}},
                {"for", {0, "F AO1 R"}}, {"was", {0, "W AH1 Z"}}, {"as", {0, "AE1 Z"}}, {"with", {0, "W IH1 DH"}}, {"he", {0, "HH IY1"}},
                {"his", {0, "HH IH1 Z"}}, {"her", {0, "HH ER1"}}, {"had", {0, "HH AE1 D"}}, {"you", {0, "Y UW1"}}, {"she", {0, "SH IY1"}},
                {"at", {0, "AE1 T"}}, {"on", {2, "AO1 N"}}, {"but", {2, "B AH1 T"}}, {"not", {2, nullptr}}, {"have", {0, "HH AE1 V"}},
                {"they", {0, "DH EY1"}}, {"from", {0, "F R AH1 M"}}, {"this", {0, "DH IH1 S"}}, {"were", {0, "W ER1"}}, {"be", {0, "B IY1"}},
                {"are", {0, "AA1 R"}}, {"which", {2, "W IH1 CH"}}, {"their", {0, "DH EH1 R"}}, {"my", {0, nullptr}}, {"we", {0, "W IY1"}},
                {"me", {0, "M IY1"}}, {"him", {0, "HH IH1 M"}}, {"been", {2, "B IH1 N"}}, {"or", {0, "AO1 R"}}, {"so", {2, nullptr}},
                {"would", {0, "W UH1 D"}}, {"will", {0, "W IH1 L"}}, {"what", {2, "W AH1 T"}}, {"who", {2, nullptr}}, {"if", {0, nullptr}},
                {"when", {2, "W EH1 N"}}, {"by", {0, nullptr}}, {"do", {0, "D UW1"}}, {"could", {0, nullptr}}, {"can", {0, "K AE1 N"}},
                {"than", {0, "DH AE1 N"}}, {"into", {2, "IH1 N T UH0"}}, {"them", {2, "DH EH1 M"}}, {"some", {2, nullptr}}, {"its", {0, "IH1 T S"}},
                {"our", {2, "AW1 ER0"}}, {"your", {0, "Y UH1 R"}}, {"i", {0, "AY1"}}, {"am", {0, "AE1 M"}}, {"i'm", {0, "AY1 M"}},
                {"it's", {0, "IH1 T S"}}, {"has", {0, "HH AE1 Z"}}, {"us", {0, "AH1 S"}}, {"any", {2, nullptr}}, {"should", {2, nullptr}},
                {"about", {2, nullptr}}, {"before", {2, nullptr}}, {"without", {2, nullptr}}, {"why", {2, "W AY1"}}, {"down", {2, nullptr}},
                {"between", {2, nullptr}}, {"under", {2, nullptr}}, {"every", {2, nullptr}}, {"here", {0, "HH IH1 R"}},
                {"must", {2, nullptr}}, {"may", {2, nullptr}}, {"might", {2, nullptr}}, {"shall", {0, "SH AE1 L"}}, {"more", {2, nullptr}},
                {"you're", {0, "Y UH1 R"}}, {"we're", {0, "W IH1 R"}}, {"they're", {0, "DH EH1 R"}}, {"he's", {0, nullptr}}, {"she's", {0, nullptr}},
                {"that's", {0, nullptr}}, {"there's", {0, nullptr}}, {"i'll", {0, nullptr}}, {"you'll", {0, nullptr}}, {"we'll", {0, nullptr}},
                {"i've", {0, nullptr}}, {"you've", {0, nullptr}}, {"we've", {0, nullptr}}, {"i'd", {0, nullptr}}, {"you'd", {0, nullptr}},
                {"there", {0, nullptr}}, {"then", {0, nullptr}}, {"through", {0, nullptr}}, {"these", {0, nullptr}}, {"where", {2, "W EH1 R"}},
                {"how", {2, nullptr}}, {"after", {2, nullptr}}, {"over", {2, nullptr}}, {"upon", {0, nullptr}}, {"such", {2, nullptr}},
                {"let's", {2, nullptr}}, {"because", {2, "B IH0 K AO1 Z"}}, {"most", {2, nullptr}}, {"just", {2, "JH AH1 S T"}}, {"did", {2, nullptr}}};
            return t;
        }

        // Pairs that are said, and that the voices learned, as one word: "in the" -> "ɪnðə"
        bool runs_together(const std::u32string& a, const std::u32string& b)
        {
            static const std::unordered_set<std::u32string> t = {U"of the", U"in the", U"on the", U"for the", U"from the", U"by the", U"of a", U"in a", U"on a", U"for a",
                                                                 U"with a", U"was a", U"it was", U"there was", U"to be", U"has been", U"have been", U"had been", U"i am", U"it is",
                                                                 U"that is", U"this is", U"out of"};
            return t.count(a + U" " + b) != 0;
        }

        // Weak words that get their stress back at the end of a clause: "what is it for?"
        bool strong_at_end(const std::u32string& w);

        // ---- pronunciations that the context decides ---------------------------------------------------------------------
        struct Pair
        {
            const char* noun;
            const char* verb;
        };
        const std::unordered_map<std::string, Pair>& noun_verb()
        {
            static const std::unordered_map<std::string, Pair> t = {
                {"record", {"R EH1 K ER0 D", "R IH0 K AO1 R D"}}, {"object", {"AA1 B JH EH0 K T", "AH0 B JH EH1 K T"}},
                {"present", {"P R EH1 Z AH0 N T", "P R IH0 Z EH1 N T"}}, {"project", {"P R AA1 JH EH0 K T", "P R AH0 JH EH1 K T"}},
                {"permit", {"P ER1 M IH0 T", "P ER0 M IH1 T"}}, {"progress", {"P R AA1 G R EH0 S", "P R AH0 G R EH1 S"}},
                {"rebel", {"R EH1 B AH0 L", "R IH0 B EH1 L"}}, {"conduct", {"K AA1 N D AH0 K T", "K AH0 N D AH1 K T"}},
                {"contract", {"K AA1 N T R AE0 K T", "K AH0 N T R AE1 K T"}}, {"conflict", {"K AA1 N F L IH0 K T", "K AH0 N F L IH1 K T"}},
                {"contest", {"K AA1 N T EH0 S T", "K AH0 N T EH1 S T"}}, {"increase", {"IH1 N K R IY0 S", "IH0 N K R IY1 S"}},
                {"insult", {"IH1 N S AH0 L T", "IH0 N S AH1 L T"}}, {"produce", {"P R OW1 D UW0 S", "P R AH0 D UW1 S"}},
                {"protest", {"P R OW1 T EH0 S T", "P R AH0 T EH1 S T"}}, {"refuse", {"R EH1 F Y UW2 Z", "R IH0 F Y UW1 Z"}},
                {"subject", {"S AH1 B JH IH0 K T", "S AH0 B JH EH1 K T"}}, {"suspect", {"S AH1 S P EH0 K T", "S AH0 S P EH1 K T"}},
                {"upset", {"AH1 P S EH0 T", "AH0 P S EH1 T"}}, {"convict", {"K AA1 N V IH0 K T", "K AH0 N V IH1 K T"}},
                {"escort", {"EH1 S K AO0 R T", "IH0 S K AO1 R T"}}, {"combat", {"K AA1 M B AE0 T", "K AH0 M B AE1 T"}},
                {"use", {"Y UW1 S", "Y UW1 Z"}}, {"house", {"HH AW1 S", "HH AW1 Z"}}, {"excuse", {"IH0 K S K Y UW1 S", "IH0 K S K Y UW1 Z"}},
                {"abuse", {"AH0 B Y UW1 S", "AH0 B Y UW1 Z"}}, {"wind", {"W IH1 N D", "W AY1 N D"}}, {"tear", {"T IH1 R", "T EH1 R"}},
                {"bow", {"B OW1", "B AW1"}}, {"wound", {"W UW1 N D", "W UW1 N D"}}, {"desert", {"D EH1 Z ER0 T", "D IH0 Z ER1 T"}},
                {"live", {"L AY1 V", "L IH1 V"}}, {"advocate", {"AE1 D V AH0 K AH0 T", "AE1 D V AH0 K EY2 T"}},
                {"separate", {"S EH1 P ER0 AH0 T", "S EH1 P ER0 EY2 T"}}, {"estimate", {"EH1 S T AH0 M AH0 T", "EH1 S T AH0 M EY2 T"}},
                {"duplicate", {"D UW1 P L AH0 K AH0 T", "D UW1 P L AH0 K EY2 T"}}, {"alternate", {"AO1 L T ER0 N AH0 T", "AO1 L T ER0 N EY2 T"}}};
            return t;
        }

        bool among(const std::u32string& w, std::initializer_list<const char32_t*> list)
        {
            for (const char32_t* s : list)
                if (w == s) return true;
            return false;
        }

        bool strong_at_end(const std::u32string& w)
        {
            return among(w, {U"to", U"of", U"at", U"for", U"from", U"with", U"on", U"in", U"by", U"is", U"was", U"are", U"am", U"were", U"be", U"been", U"do", U"did", U"have", U"has", U"had",
                             U"can", U"could", U"would", U"will", U"should", U"must", U"may", U"might", U"not", U"so", U"that", U"this", U"these", U"there", U"then", U"through", U"more",
                             U"most", U"some", U"any", U"what", U"who", U"when", U"where", U"how", U"why", U"which", U"after", U"over", U"about", U"before", U"without", U"down", U"under", U"here"});
        }

        bool verb_follows(const std::u32string& previous)
        {
            return among(previous, {U"to", U"will", U"would", U"can", U"could", U"should", U"must", U"may", U"might", U"shall", U"i", U"you", U"we", U"they",
                                    U"don't", U"didn't", U"doesn't", U"let's", U"please", U"cannot", U"can't", U"won't", U"couldn't", U"shouldn't", U"wouldn't",
                                    U"never", U"always", U"i'll", U"you'll", U"we'll", U"they'll", U"he'll", U"she'll", U"not", U"who", U"did", U"do"});
        }

        // Returns true when the context chose a pronunciation
        bool homograph(const std::u32string& w, const std::u32string& previous, const std::u32string& next, Codes& out)
        {
            if (w == U"read")
            {
                out = arpa(among(previous, {U"have", U"has", U"had", U"was", U"been", U"be", U"is", U"are", U"were", U"i've", U"you've", U"already", U"he", U"she", U"well"}) ? "R EH1 D" : "R IY1 D");
                return true;
            }
            if (w == U"lead")
            {
                out = arpa(among(next, {U"pipe", U"pipes", U"bullet", U"bullets", U"poisoning"}) || (previous == U"of" && next.empty()) ? "L EH1 D" : "L IY1 D");
                return true;
            }
            if (w == U"close")
            {
                out = arpa(among(next, {U"to", U"by", U"call", U"friend", U"friends", U"enough", U"combat", U"quarters", U"range"}) ||
                                   among(previous, {U"too", U"so", U"very", U"is", U"was", U"are", U"were", U"get", U"getting", U"stay", U"that", U"how", U"it's", U"you're", U"we're"})
                               ? "K L OW1 S"
                               : "K L OW1 Z");
                return true;
            }
            if (w == U"live")
            {
                out = arpa(among(next, {U"music", U"show", U"stream", U"ammo", U"ammunition", U"wire", U"tv", U"broadcast", U"concert", U"event", U"audience", U"fire"}) ||
                                   among(previous, {U"go", U"going", U"goes", U"went", U"streaming"})
                               ? "L AY1 V"
                               : "L IH1 V");
                return true;
            }
            if (w == U"bow" && previous == U"a" && next.empty())
            {
                out = arpa("B OW1");
                return true;
            }
            const auto it = noun_verb().find(encode(w));
            if (it == noun_verb().end()) return false;
            const bool verb = verb_follows(previous) || (w == U"use" && !among(previous, {U"the", U"a", U"any", U"no", U"of", U"my", U"your", U"its", U"his", U"her", U"much"})) ||
                              (w == U"tear" && among(next, {U"down", U"apart", U"up", U"it", U"them"})) ||
                              (w == U"refuse" && !among(previous, {U"the", U"of"}));
            out = arpa(verb ? it->second.verb : it->second.noun);
            return true;
        }

        // ---- spelling aloud ----------------------------------------------------------------------------------------------
        Codes letter_name(char32_t c, bool american)
        {
            static const char* const kNames[26] = {"EY1", "B IY1", "S IY1", "D IY1", "IY1", "EH1 F", "JH IY1", "EY1 CH", "AY1", "JH EY1", "K EY1", "EH1 L", "EH1 M",
                                                   "EH1 N", "OW1", "P IY1", "K Y UW1", "AA1 R", "EH1 S", "T IY1", "Y UW1", "V IY1", "D AH1 B AH0 L Y UW0", "EH1 K S", "W AY1", "Z IY1"};
            c = lower(c);
            if (c < U'a' || c > U'z') return {};
            return arpa(c == U'z' && !american ? "Z EH1 D" : kNames[c - U'a']);
        }

        bool has_vowel_letter(const std::u32string& w)
        {
            for (char32_t c : w)
                if (c == U'a' || c == U'e' || c == U'i' || c == U'o' || c == U'u' || c == U'y') return true;
            return false;
        }

        bool ends(const std::u32string& w, std::u32string_view tail) { return w.size() >= tail.size() && w.compare(w.size() - tail.size(), tail.size(), tail) == 0; }
        bool has(const std::u32string& w, std::u32string_view part) { return w.find(part) != std::u32string::npos; }

        // Letters outside a-z that English texts contain (café, naïve)
        std::string ascii(const std::u32string& w)
        {
            std::string o;
            for (char32_t c : w)
            {
                if (c < 128) o.push_back(static_cast<char>(c));
                else if (c >= 0xE0 && c <= 0xE5) o.push_back('a');
                else if (c == 0xE6) o += "ae";
                else if (c == 0xE7) o.push_back('c');
                else if (c >= 0xE8 && c <= 0xEB) o.push_back('e');
                else if (c >= 0xEC && c <= 0xEF) o.push_back('i');
                else if (c == 0xF1) o.push_back('n');
                else if ((c >= 0xF2 && c <= 0xF6) || c == 0xF8) o.push_back('o');
                else if (c >= 0xF9 && c <= 0xFC) o.push_back('u');
                else if (c == 0xFD || c == 0xFF) o.push_back('y');
                else if (c == 0xDF) o += "ss";
                else if (c == 0x142) o.push_back('l');
                else if (c == 0x153) o += "oe";
                else if (c == 0x161 || c == 0x15B) o.push_back('s');
                else if (c == 0x10D || c == 0x107) o.push_back('c');
                else if (c == 0x17E || c == 0x17A || c == 0x17C) o.push_back('z');
            }
            return o;
        }

        bool sibilant(std::uint8_t c) { return c == S || c == Z || c == SH || c == ZH || c == CH || c == JH; }
        bool voiceless(std::uint8_t c) { return c == P || c == T || c == K || c == F || c == TH || c == S || c == SH || c == CH || c == HH; }

        void add_s(Codes& c)
        {
            if (c.empty()) return;
            if (sibilant(c.back())) c.push_back(make(IH, 0)), c.push_back(Z);
            else c.push_back(voiceless(c.back()) ? S : Z);
        }
        void add_ed(Codes& c)
        {
            if (c.empty()) return;
            if (c.back() == T || c.back() == D) c.push_back(make(IH, 0)), c.push_back(D);
            else c.push_back(voiceless(c.back()) ? T : D);
        }
        void append(Codes& c, const char* more)
        {
            const Codes m = arpa(more);
            c.insert(c.end(), m.begin(), m.end());
        }

        // The base of an inflected word: hopped -> hop, making -> make, tried -> try
        bool base_form(const std::string& stem, Codes& c)
        {
            if (stem.size() < 2) return false;
            if (stem.size() > 3 && stem[stem.size() - 1] == stem[stem.size() - 2] && dict_find(stem.substr(0, stem.size() - 1), c)) return true;
            if (dict_find(stem, c)) return true;
            if (dict_find(stem + "e", c)) return true;
            return stem.back() == 'i' && dict_find(stem.substr(0, stem.size() - 1) + "y", c);
        }

        bool derived(const std::string& w, Codes& c)
        {
            const auto tail = [&w](const char* t, std::string& stem) {
                const std::string_view s(t);
                if (w.size() < s.size() + 3 || w.compare(w.size() - s.size(), s.size(), s) != 0) return false;
                stem = w.substr(0, w.size() - s.size());
                return true;
            };
            std::string stem;
            if (w.size() > 2 && w.compare(w.size() - 2, 2, "'s") == 0)
            {
                stem = w.substr(0, w.size() - 2);
                if (!dict_find(stem, c) && !derived(stem, c)) c = letters_to_sound(stem);
                add_s(c);
                return true;
            }
            if (tail("ies", stem) && dict_find(stem + "y", c)) { add_s(c); return true; }
            if (tail("es", stem) && (dict_find(stem, c) || dict_find(stem + "e", c))) { add_s(c); return true; }
            if (w.back() == 's' && tail("s", stem) && stem.back() != 's' && dict_find(stem, c)) { add_s(c); return true; }
            if (tail("ed", stem) && base_form(stem, c)) { add_ed(c); return true; }
            if (tail("ing", stem) && base_form(stem, c)) { append(c, "IH0 NG"); return true; }
            static const struct { const char* tail; const char* codes; } kSuffix[] = {
                {"ers", "ER0 Z"}, {"er", "ER0"}, {"est", "AH0 S T"}, {"ly", "L IY0"}, {"ness", "N AH0 S"}, {"less", "L AH0 S"}, {"ful", "F AH0 L"},
                {"ment", "M AH0 N T"}, {"ments", "M AH0 N T S"}, {"ish", "IH0 SH"}, {"like", "L AY2 K"}, {"able", "AH0 B AH0 L"}, {"y", "IY0"}};
            for (const auto& s : kSuffix)
                if (tail(s.tail, stem) && base_form(stem, c)) { append(c, s.codes); return true; }
            static const struct { const char* head; const char* codes; } kPrefix[] = {
                {"un", "AH0 N"}, {"re", "R IY2"}, {"non", "N AA2 N"}, {"over", "OW2 V ER0"}, {"under", "AH2 N D ER0"}, {"mega", "M EH2 G AH0"},
                {"super", "S UW2 P ER0"}, {"anti", "AE2 N T IY0"}, {"multi", "M AH2 L T IY0"}, {"pre", "P R IY2"}, {"mis", "M IH2 S"}};
            for (const auto& p : kPrefix)
            {
                const std::string_view h(p.head);
                if (w.size() < h.size() + 3 || w.compare(0, h.size(), h) != 0) continue;
                Codes rest;
                if (!dict_find(w.substr(h.size()), rest)) continue;
                c = arpa(p.codes);
                c.insert(c.end(), rest.begin(), rest.end());
                return true;
            }
            return false;
        }

        // moonblade = moon + blade
        bool compound(const std::string& w, Codes& c)
        {
            if (w.size() < 7) return false;
            for (std::size_t distance = 0; distance < w.size(); ++distance)
            {
                for (const int side : {0, 1})
                {
                    const std::size_t cut = side ? (w.size() + 1) / 2 + distance : (w.size() + 1) / 2 - std::min(distance, (w.size() + 1) / 2);
                    if (cut < 3 || cut + 3 > w.size()) continue;
                    Codes a, b;
                    if (!dict_find(w.substr(0, cut), a)) continue;
                    const std::string right = w.substr(cut);
                    if (!dict_find(right, b) && !derived(right, b)) continue;
                    for (std::uint8_t& x : b)
                        if (vowel(x) && stress(x) == 1) x = with_stress(x, 2);
                    c = a;
                    c.insert(c.end(), b.begin(), b.end());
                    return true;
                }
            }
            return false;
        }

        // British "a" of bath, dance...
        bool bath(const std::string& w)
        {
            static const std::unordered_set<std::string> t = {
                "after", "afterward", "ask", "answer", "bath", "path", "grass", "glass", "glasse", "class", "classe", "pass", "passe", "past", "last", "fast", "cast", "castle", "master",
                "disaster", "plaster", "vast", "blast", "mask", "task", "basket", "branch", "branche", "chance", "chanc", "dance", "danc", "advance", "advanc", "france",
                "glance", "glanc", "lance", "trance", "plant", "grant", "can't", "half", "calf", "laugh", "laughter", "craft", "draft", "shaft", "staff", "raft", "aunt",
                "example", "sample", "command", "demand", "rather", "passport", "nasty", "ghastly", "casket", "rascal", "forecast", "broadcast", "afternoon", "flask", "gasp", "grasp",
                "clasp", "brass", "minecraft", "warcraft", "aircraft", "mastery", "masterpiece", "daft", "shan't", "slander", "commander", "enhance", "enhanc", "bathroom"};
            if (t.count(w)) return true;
            for (const char* s : {"s", "ed", "ing", "er", "ers", "est", "d", "r", "'s", "y", "ly"})
            {
                const std::string_view v(s);
                if (w.size() > v.size() + 2 && w.compare(w.size() - v.size(), v.size(), v) == 0 && t.count(w.substr(0, w.size() - v.size()))) return true;
            }
            return false;
        }

        // ---- numbers -----------------------------------------------------------------------------------------------------
        const char32_t* const kOnes[] = {U"zero", U"one", U"two", U"three", U"four", U"five", U"six", U"seven", U"eight", U"nine", U"ten", U"eleven", U"twelve",
                                         U"thirteen", U"fourteen", U"fifteen", U"sixteen", U"seventeen", U"eighteen", U"nineteen"};
        const char32_t* const kTens[] = {U"", U"", U"twenty", U"thirty", U"forty", U"fifty", U"sixty", U"seventy", U"eighty", U"ninety"};

        void below_hundred(Words& o, int n)
        {
            if (n < 20) o.emplace_back(kOnes[n]);
            else
            {
                o.emplace_back(kTens[n / 10]);
                if (n % 10) o.emplace_back(kOnes[n % 10]);
            }
        }

        void below_thousand(Words& o, int n, bool british)
        {
            if (n >= 100)
            {
                o.emplace_back(kOnes[n / 100]);
                o.emplace_back(U"hundred");
                if (n % 100 == 0) return;
                if (british) o.emplace_back(U"and");
                n %= 100;
            }
            below_hundred(o, n);
        }

        Words digit_by_digit(const std::u32string& d)
        {
            Words o;
            for (char32_t c : d)
                if (is_digit(c)) o.emplace_back(kOnes[c - U'0']);
            return o;
        }

        Words cardinal(std::u32string d, bool british)
        {
            while (d.size() > 1 && d[0] == U'0') d.erase(0, 1);
            if (d.size() > 15) return digit_by_digit(d);
            static const char32_t* const kScale[] = {U"", U"thousand", U"million", U"billion", U"trillion"};
            Words o;
            while (d.size() % 3) d.insert(0, 1, U'0');
            const std::size_t groups = d.size() / 3;
            for (std::size_t g = 0; g < groups; ++g)
            {
                const int n = static_cast<int>((d[g * 3] - U'0') * 100 + (d[g * 3 + 1] - U'0') * 10 + (d[g * 3 + 2] - U'0'));
                const std::size_t scale = groups - 1 - g;
                if (n == 0) continue;
                if (british && scale == 0 && n < 100 && !o.empty()) o.emplace_back(U"and");
                below_thousand(o, n, british);
                if (scale) o.emplace_back(kScale[scale]);
            }
            if (o.empty()) o.emplace_back(U"zero");
            return o;
        }

        // =============================================================================================================
        class English final : public Language
        {
        public:
            explicit English(Accent a) : accent_(a) {}

            char32_t decimal_mark() const override { return U'.'; }
            bool keeps_apostrophe() const override { return true; }
            bool is_ordinal_suffix(const std::u32string& s) const override { return among(s, {U"st", U"nd", U"rd", U"th"}); }
            bool knows(const std::u32string& w) const override
            {
                Codes c;
                return dict_find(encode(w), c);
            }

            std::vector<std::u32string> number(const std::u32string& digits, const std::u32string& next, char32_t before) const override
            {
                (void)next;
                const std::size_t dot = digits.find(U'.');
                const std::u32string whole = digits.substr(0, dot);
                Words o;
                if (dot == std::u32string::npos && whole.size() == 4 && before != U'#' && whole[0] != U'0')
                {
                    const int n = std::stoi(encode(whole));
                    // years, and "fifteen hundred"
                    if (n >= 1100 && n < 2100 && n % 1000 >= 10 && !(n >= 2000 && n < 2010))
                    {
                        below_hundred(o, n / 100);
                        if (n % 100 == 0) o.emplace_back(U"hundred");
                        else if (n % 100 < 10) { o.emplace_back(U"oh"); below_hundred(o, n % 100); }
                        else below_hundred(o, n % 100);
                        return o;
                    }
                }
                if (whole.size() > 1 && whole[0] == U'0') o = digit_by_digit(whole); // 007
                else o = cardinal(whole, british());
                if (dot != std::u32string::npos)
                {
                    o.emplace_back(U"point");
                    const Words f = digit_by_digit(digits.substr(dot + 1));
                    o.insert(o.end(), f.begin(), f.end());
                }
                return o;
            }

            std::vector<std::u32string> ordinal(const std::u32string& digits) const override
            {
                Words o = cardinal(digits, british());
                std::u32string& w = o.back();
                static const struct { const char32_t* a; const char32_t* b; } kOdd[] = {{U"one", U"first"}, {U"two", U"second"}, {U"three", U"third"}, {U"five", U"fifth"},
                                                                                       {U"eight", U"eighth"}, {U"nine", U"ninth"}, {U"twelve", U"twelfth"}};
                for (const auto& k : kOdd)
                    if (w == k.a) { w = k.b; return o; }
                if (w.back() == U'y') { w.pop_back(); w += U"ieth"; }
                else w += U"th";
                return o;
            }

            std::vector<std::u32string> symbol(char32_t c) const override
            {
                switch (c)
                {
                case U'&': return {U"and"};
                case U'+': return {U"plus"};
                case U'=': return {U"equals"};
                case U'%': return {U"percent"};
                case U'@': return {U"at"};
                case U'#': return {U"number"};
                case U'/': return {U"slash"};
                case 0xB0: return {U"degrees"};
                case 0x2212: return {U"minus"};
                case 0xD7: return {U"times"};
                case 0xF7: return {U"divided", U"by"};
                case 0xBD: return {U"one", U"half"};
                case 0xBC: return {U"one", U"quarter"};
                case 0xBE: return {U"three", U"quarters"};
                case U'$': return {U"dollars"};
                case 0x20AC: return {U"euros"};
                case 0xA3: return {U"pounds"};
                default: return {};
                }
            }

            std::vector<std::u32string> money(const std::u32string& whole, const std::u32string& cents, char32_t sign) const override
            {
                Words o = cardinal(whole, british());
                const bool one = whole == U"1";
                if (cents.size() != 2 && !cents.empty())
                {
                    o.emplace_back(U"point"); // $1.5 million
                    const Words f = digit_by_digit(cents);
                    o.insert(o.end(), f.begin(), f.end());
                }
                o.emplace_back(sign == U'$' ? (one ? U"dollar" : U"dollars") : sign == 0x20AC ? (one ? U"euro" : U"euros") : sign == 0xA3 ? (one ? U"pound" : U"pounds") : U"yen");
                if (cents.size() == 2 && cents != U"00")
                {
                    o.emplace_back(U"and");
                    const Words f = cardinal(cents, british());
                    o.insert(o.end(), f.begin(), f.end());
                    o.emplace_back(sign == 0xA3 ? U"pence" : cents == U"01" ? U"cent" : U"cents");
                }
                return o;
            }

            std::vector<std::u32string> time(int h, int m) const override
            {
                Words o;
                below_hundred(o, h);
                if (m == 0) o.emplace_back(h >= 1 && h <= 12 ? U"o'clock" : U"hundred");
                else
                {
                    if (m < 10) o.emplace_back(U"oh");
                    below_hundred(o, m);
                }
                return o;
            }

            std::vector<std::u32string> unit(const std::u32string& u, bool one) const override
            {
                static const struct { const char32_t* u; const char32_t* s; const char32_t* p; } kUnits[] = {
                    {U"km", U"kilometer", U"kilometers"}, {U"cm", U"centimeter", U"centimeters"}, {U"mm", U"millimeter", U"millimeters"}, {U"m", U"meter", U"meters"},
                    {U"kg", U"kilogram", U"kilograms"}, {U"mg", U"milligram", U"milligrams"}, {U"g", U"gram", U"grams"}, {U"lb", U"pound", U"pounds"}, {U"lbs", U"pound", U"pounds"},
                    {U"oz", U"ounce", U"ounces"}, {U"ft", U"foot", U"feet"}, {U"mi", U"mile", U"miles"}, {U"ml", U"milliliter", U"milliliters"}, {U"s", U"second", U"seconds"},
                    {U"ms", U"millisecond", U"milliseconds"}, {U"sec", U"second", U"seconds"}, {U"min", U"minute", U"minutes"}, {U"mins", U"minute", U"minutes"}, {U"hr", U"hour", U"hours"},
                    {U"hrs", U"hour", U"hours"}, {U"MB", U"megabyte", U"megabytes"}, {U"GB", U"gigabyte", U"gigabytes"}, {U"KB", U"kilobyte", U"kilobytes"}, {U"Hz", U"hertz", U"hertz"}};
                for (const auto& k : kUnits)
                    if (u == k.u) return {one ? k.s : k.p};
                if (u == U"mph") return {one ? U"mile" : U"miles", U"per", U"hour"};
                if (u == U"km/h" || u == U"kph") return {one ? U"kilometer" : U"kilometers", U"per", U"hour"};
                if (u == U"m/s") return {one ? U"meter" : U"meters", U"per", U"second"};
                return {};
            }

            std::u32string abbreviation(const std::u32string& w) const override
            {
                static const std::unordered_map<std::string, const char32_t*> t = {
                    {"mr", U"mister"}, {"mrs", U"missus"}, {"ms", U"miz"}, {"dr", U"doctor"}, {"prof", U"professor"}, {"st", U"saint"}, {"capt", U"captain"}, {"sgt", U"sergeant"},
                    {"lt", U"lieutenant"}, {"col", U"colonel"}, {"gen", U"general"}, {"jr", U"junior"}, {"sr", U"senior"}, {"vs", U"versus"}, {"etc", U"etcetera"}, {"eg", U"for example"},
                    {"ie", U"that is"}, {"approx", U"approximately"}, {"dept", U"department"}, {"lv", U"level"}, {"lvl", U"level"}, {"vol", U"volume"}, {"inc", U"incorporated"}};
                const auto it = t.find(encode(w));
                return it == t.end() ? std::u32string() : std::u32string(it->second);
            }

            void speak(const std::vector<SpokenWord>& words, const UserDictionary* user, Sentence& out) const override
            {
                struct Item
                {
                    Codes codes;
                    std::u32string ipa; // ready (user dictionary, raw phonemes)
                    int level = 1;      // stress of the word: 0 none, 1 primary, 2 secondary
                    bool vowel_first = false;
                };
                std::vector<Item> items(words.size());
                for (std::size_t i = 0; i < words.size(); ++i)
                {
                    Item& it = items[i];
                    const SpokenWord& w = words[i];
                    const std::u32string low = lower(w.written);
                    if (!w.raw.empty())
                    {
                        it.ipa = w.raw;
                        continue;
                    }
                    if (user)
                    {
                        const auto f = user->find(encode(low));
                        if (f != user->end())
                        {
                            it.ipa = f->second;
                            continue;
                        }
                    }
                    const std::u32string previous = i > 0 && !words[i - 1].after ? lower(words[i - 1].written) : U"";
                    const std::u32string next = i + 1 < words.size() && !w.after ? lower(words[i + 1].written) : U"";
                    const bool last = i + 1 == words.size() || w.after != 0;
                    const std::string key = encode(low);
                    const auto weak = weak_words().find(key);
                    if (w.caps && spell(w.written, low)) it.codes = spelled(low);
                    else if (low.size() == 1 && !among(low, {U"a", U"i"})) it.codes = spelled(low);
                    else if (low == U"a" && (w.caps || last)) it.codes = arpa("EY1");
                    else if (weak != weak_words().end())
                    {
                        if (weak->second.codes) it.codes = arpa(weak->second.codes);
                        else dict_find(key, it.codes);
                        it.level = weak->second.level;
                        if (last && strong_at_end(low))
                        {
                            it.level = 1;
                            if (key == "to") it.codes = arpa("T UW1");
                        }
                        if (w.caps) it.level = 1; // "I am THE king"
                    }
                    else if (!homograph(low, previous, next, it.codes)) it.codes = pronounce(low);
                    it.vowel_first = !it.codes.empty() && vowel(it.codes[0]);
                }
                // a clause needs at least one stressed word
                std::size_t from = 0;
                for (std::size_t i = 0; i < words.size(); ++i)
                {
                    if (i + 1 < words.size() && !words[i].after) continue;
                    bool any = false;
                    for (std::size_t k = from; k <= i; ++k) any = any || items[k].level == 1;
                    if (!any) items[i].level = 1;
                    from = i + 1;
                }
                for (std::size_t i = 0; i < words.size(); ++i)
                {
                    Item& it = items[i];
                    const bool joined = i + 1 < words.size() && !words[i].after;
                    if (it.ipa.empty())
                    {
                        const std::u32string low = lower(words[i].written);
                        const bool vowel_next = joined && items[i + 1].vowel_first;
                        if (vowel_next && low == U"the") it.codes = arpa("DH IH0");
                        if (vowel_next && low == U"to" && it.level == 0) it.codes = arpa("T UH0");
                        const bool weak_next = vowel_next && it.level != 1 && items[i + 1].level == 0; // "it is", "what I"
                        it.ipa = ipa(it.codes, low, it.level, vowel_next, weak_next);
                    }
                    if (it.ipa.empty()) continue;
                    const bool glued = i > 0 && !words[i - 1].after && words[i].raw.empty() && runs_together(lower(words[i - 1].written), lower(words[i].written));
                    if (!out.phones.empty() && !glued)
                    {
                        out.phones.push_back(U' ');
                        out.word.push_back(-1);
                    }
                    for (char32_t c : it.ipa)
                    {
                        out.phones.push_back(c);
                        out.word.push_back(words[i].word);
                    }
                    if (words[i].after && i + 1 < words.size())
                    {
                        out.phones.push_back(words[i].after);
                        out.word.push_back(-1);
                    }
                }
            }

        private:
            bool british() const { return accent_ != Accent::EnglishUS; }

            // Is a word in capitals an abbreviation to be spelled?
            bool spell(const std::u32string& written, const std::u32string& low) const
            {
                if (has(low, U"'")) return false;
                if (written == U"US" || written == U"UK" || written == U"TV" || written == U"AI" || written == U"PC" || written == U"HP" || written == U"XP" || written == U"MP") return true;
                if (weak_words().count(encode(low)) || knows(low)) return false;
                return low.size() <= 3 || !has_vowel_letter(low);
            }

            Codes spelled(const std::u32string& w) const
            {
                Codes o;
                std::size_t last = 0;
                for (char32_t c : w)
                {
                    Codes n = letter_name(c, !british());
                    if (n.empty()) continue;
                    for (std::uint8_t& x : n) x = with_stress(x, stress(x) == 1 ? 2 : stress(x));
                    last = o.size();
                    o.insert(o.end(), n.begin(), n.end());
                }
                for (std::size_t i = last; i < o.size(); ++i)
                    if (vowel(o[i]) && stress(o[i]) == 2)
                    {
                        o[i] = with_stress(o[i], 1);
                        break;
                    }
                return o;
            }

            Codes pronounce(const std::u32string& w) const
            {
                const std::string s = ascii(w);
                Codes c;
                if (s.empty()) return c;
                static const std::unordered_map<std::string, const char*> kOwn = {
                    {"gamemaker", "G EY1 M M EY2 K ER0"}, {"ok", "OW2 K EY1"}, {"okay", "OW2 K EY1"}, {"hmm", "HH AH1 M"}, {"hm", "HH AH1 M"}, {"mana", "M AA1 N AH0"},
                    {"every", "EH1 V R IY0"}, {"elf", "EH1 L F"}, {"orc", "AO1 R K"}, {"orcs", "AO1 R K S"}, {"goblin", "G AA1 B L AH0 N"}, {"goblins", "G AA1 B L AH0 N Z"}, {"loot", "L UW1 T"},
                    {"respawn", "R IY2 S P AO1 N"}, {"miz", "M IH1 Z"}, {"oh", "OW1"}, {"ugh", "AH1 G"}, {"shh", "SH AH1"}, {"aha", "AA2 HH AA1"}, {"haha", "HH AA2 HH AA1"},
                    {"etcetera", "EH2 T S EH1 T ER0 AH0"}, {"piper", "P AY1 P ER0"}, {"didn't", "D IH1 D AH0 N T"}};
                const auto own = kOwn.find(s);
                if (own != kOwn.end()) return arpa(own->second);
                if (dict_find(s, c) || derived(s, c) || compound(s, c)) return c;
                c = letters_to_sound(s);
                // an unknown word without a stressed vowel gets one
                bool any = false;
                for (std::uint8_t x : c) any = any || (vowel(x) && stress(x) == 1);
                if (!any)
                    for (std::uint8_t& x : c)
                        if (vowel(x)) { x = with_stress(x, 1); break; }
                return c;
            }

            // ARPABET -> the IPA of the voice's accent
            std::u32string ipa(const Codes& c, const std::u32string& w, int level, bool vowel_next, bool weak_next) const
            {
                const bool us = accent_ == Accent::EnglishUS, rp = accent_ == Accent::EnglishRP;
                std::u32string o;
                const std::size_t n = c.size();
                std::size_t main = n; // only the last primary stress is one: "nineteen"
                for (std::size_t i = 0; i < n; ++i)
                    if (vowel(c[i]) && stress(c[i]) == 1) main = i;
                int vowels_seen = 0;
                const std::u32string letters = vowel_letters(c, w);
                const bool is_bath = !us && bath(ascii(w));
                const bool open_o = has(w, U"au") || has(w, U"aw") || has(w, U"al") || has(w, U"ough") || has(w, U"oa") || has(w, U"wa") || has(w, U"oor");
                const bool spelled_o = has(w, U"o") || has(w, U"wa") || has(w, U"wha") || has(w, U"ach");
                const bool british_o = !us && among(w, {U"of", U"was", U"what", U"from", U"because", U"wasn't", U"what's"});
                for (std::size_t i = 0; i < n; ++i)
                {
                    const std::uint8_t x = c[i];
                    const std::uint8_t next = i + 1 < n ? c[i + 1] : 0, before = i > 0 ? c[i - 1] : 0;
                    const bool next_vowel = next ? vowel(next) : vowel_next;
                    if (!vowel(x))
                    {
                        // button, certain: a stop in the throat and a syllable made of n
                        if (us && x == T && before && (vowel(before) || before == R) && next == make(AH, 0) && i + 2 < n && c[i + 2] == N && (i + 3 == n || !vowel(c[i + 3])))
                        {
                            o += U"ʔn̩";
                            ++vowels_seen;
                            i += 2;
                            continue;
                        }
                        consonant(o, c, i, next_vowel, us, weak_next);
                        continue;
                    }
                    const int v = which(x);
                    int s = stress(x);
                    if (s == 1 && i != main) s = 0;
                    ++vowels_seen;
                    if (s == 1 && level == 0) s = 0;
                    else if (s == 1 && level == 2) s = 2;
                    if (s == 1) o.push_back(0x2C8);
                    else if (s == 2) o.push_back(0x2CC);
                    const bool full = stress(x) != 0;
                    const bool r = next == R && !(i + 2 < n && vowel(c[i + 2])); // R in the same syllable
                    const bool last = i + 1 == n;
                    switch (v)
                    {
                    case AA:
                        if (us || next == R) o += U"ɑː";
                        else o += spelled_o ? U"ɒ" : U"ɑː";
                        break;
                    case AE: o += is_bath ? U"ɑː" : accent_ == Accent::EnglishGB ? U"a" : U"æ"; break;
                    case AH:
                        if (full) o += british_o ? U"ɒ" : U"ʌ";
                        else if (i == 0 && w[0] == U'a') o += U"ɐ";
                        else if (i == 0 && w.rfind(U"un", 0) == 0) o += U"ʌ";
                        else if (us && reduced_i(c, i, w)) o += U"ᵻ";
                        else if (last && rp && w.back() == U'a') o += U"ɐ";
                        else if (short_i(c, i, letters, vowels_seen, w)) o += U"ɪ"; // animal, pocket
                        else o += U"ə";
                        break;
                    case AO:
                        if (next == R) o += U"ɔː";
                        else if (british_o || (!us && !open_o && has(w, U"o"))) o += U"ɒ";
                        else if (us && !open_o && has(w, U"o") && (next == F || next == S || next == TH || next == NG)) o += U"ɔ";
                        else o += U"ɔː";
                        break;
                    case AW: o += U"aʊ"; break;
                    case AY: o += U"aɪ"; break;
                    case EH: o += !us && next == R ? (r ? U"eə" : U"ɛ") : U"ɛ"; break;
                    case ER:
                        if (full) o += U"ɜː";
                        else if (us) o += U"ɚ";
                        else o += last && rp && !vowel_next ? U"ɐ" : U"ə";
                        if (next ? vowel(next) : vowel_next) o += U"ɹ";
                        break;
                    case EY: o += U"eɪ"; break;
                    case IH:
                        if (next == R && (full || r)) o += us ? U"ɪ" : U"iə";
                        else if (!full && us && reduced_i(c, i, w)) o += U"ᵻ";
                        else o += U"ɪ";
                        break;
                    case IY:
                        if (next == R) o += us ? U"ɪ" : U"iə";
                        else if (full) o += U"iː";
                        else if (i + 2 < n && !vowel(next) && vowels_seen == 1) o += us ? U"ᵻ" : U"ɪ"; // return, before
                        else o += rp && !next_vowel ? U"ɪ" : U"i";
                        break;
                    case OW: o += us ? U"oʊ" : U"əʊ"; break;
                    case OY: o += U"ɔɪ"; break;
                    case UH: o += !us && r && has(w, U"your") ? U"ɔː" : !us && r ? U"ʊə" : U"ʊ"; break;
                    case UW: o += !full && next_vowel && next ? U"u" : U"uː"; break;
                    default: break;
                    }
                    // a glide links i and a following vowel of the same word: "being", "idea", "quiet"
                    if (next && vowel(next) && (v == IY || v == AY || v == EY || v == OY)) o.push_back(0x2B2);
                }
                return o;
            }

            // The letter that every vowel sound is written with; empty when the word is not that regular
            static std::u32string vowel_letters(const Codes& c, const std::u32string& w)
            {
                std::u32string o;
                const auto is = [&](std::size_t i) { return i < w.size() && (has(U"aeiou", w.substr(i, 1)) || (w[i] == U'y' && i > 0)); };
                for (std::size_t i = 0; i < w.size(); ++i)
                    if (is(i) && (i == 0 || !is(i - 1))) o.push_back(w[i]);
                std::size_t sounds = 0;
                for (std::uint8_t x : c) sounds += vowel(x) ? 1 : 0;
                if (o.size() == sounds + 1 && w.size() > 2 && (w.back() == U'e' || ends(w, U"ed") || ends(w, U"es")) && !is(w.size() - (w.back() == U'e' ? 2 : 3))) o.pop_back();
                return o.size() == sounds ? o : std::u32string();
            }
            static bool short_i(const Codes& c, std::size_t i, const std::u32string& letters, int nth, const std::u32string& w)
            {
                if (letters.empty() || i + 1 >= c.size()) return false;
                const char32_t l = letters[static_cast<std::size_t>(nth) - 1];
                if (l == U'i') return !(c[i + 1] == L && i + 2 == c.size()) && !has(w, U"ion");
                return l == U'e' && (ends(w, U"et") || ends(w, U"ets") || ends(w, U"est")) && c[i + 1] != L && (i + 2 == c.size() || i + 3 == c.size());
            }

            // The short unstressed vowel of wanted, houses, believe, ability
            static bool reduced_i(const Codes& c, std::size_t i, const std::u32string& w)
            {
                const std::size_t n = c.size();
                if (i + 2 == n && (c[i + 1] == D && ends(w, U"ed"))) return true;
                if (i + 2 == n && c[i + 1] == Z && (ends(w, U"es") || ends(w, U"'s"))) return true;
                if (i + 3 == n && c[i + 1] == T && vowel(c[i + 2]) && ends(w, U"ity")) return true;
                bool first = true;
                for (std::size_t k = 0; k < i; ++k) first = first && !vowel(c[k]);
                if (first && which(c[i]) == IH && n > i + 2)
                {
                    for (const char32_t* p : {U"be", U"de", U"re", U"pre", U"e", U"se"})
                        if (w.rfind(p, 0) == 0) return true;
                }
                return false;
            }

            static void consonant(std::u32string& o, const Codes& c, std::size_t i, bool next_vowel, bool us, bool weak_after)
            {
                const std::size_t n = c.size();
                const std::uint8_t next = i + 1 < n ? c[i + 1] : 0, before = i > 0 ? c[i - 1] : 0;
                switch (c[i])
                {
                case B: o += U"b"; break;
                case CH: o += U"tʃ"; break;
                case D: o += U"d"; break;
                case DH: o += U"ð"; break;
                case F: o += U"f"; break;
                case G: o += U"ɡ"; break;
                case HH: o += U"h"; break;
                case JH: o += U"dʒ"; break;
                case K: o += U"k"; break;
                case L: o += U"l"; break;
                case M: o += U"m"; break;
                case N: o += U"n"; break;
                case NG: o += U"ŋ"; break;
                case P: o += U"p"; break;
                case R:
                    if (us || next_vowel) o += U"ɹ";
                    break;
                case S: o += U"s"; break;
                case SH: o += U"ʃ"; break;
                case T:
                {
                    const bool open = before && (vowel(before) || before == R);
                    const bool weak_next = next ? vowel(next) && stress(next) == 0 : weak_after;
                    if (us && open && weak_next)
                    {
                        o += U"ɾ";
                    }
                    else o += U"t";
                    break;
                }
                case TH: o += U"θ"; break;
                case VV: o += U"v"; break;
                case W: o += U"w"; break;
                case Y: o += U"j"; break;
                case Z: o += U"z"; break;
                case ZH: o += U"ʒ"; break;
                default: break;
                }
            }

            Accent accent_;
        };
    }

    const Language& english(Accent a)
    {
        static const English us(Accent::EnglishUS), gb(Accent::EnglishGB), rp(Accent::EnglishRP);
        return a == Accent::EnglishUS ? us : a == Accent::EnglishRP ? rp : gb;
    }
}
