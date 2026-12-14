// The part of the text front end that every language shares: characters, words, numbers, sentences
#include "pp_text.h"

#include <algorithm>

namespace gpp
{
    // =================================================================================================================
    // Characters
    // =================================================================================================================

    std::u32string decode(std::string_view s)
    {
        std::u32string out;
        out.reserve(s.size());
        std::size_t i = 0;
        while (i < s.size())
        {
            const unsigned char c = static_cast<unsigned char>(s[i]);
            std::size_t n = 0;
            char32_t v = c;
            bool good = true;
            if (c >= 0xF0 && c < 0xF5) { n = 3; v = c & 0x07; }
            else if (c >= 0xE0 && c < 0xF0) { n = 2; v = c & 0x0F; }
            else if (c >= 0xC2 && c < 0xE0) { n = 1; v = c & 0x1F; }
            else if (c >= 0x80) good = false;
            std::size_t k = 1;
            for (; good && k <= n; ++k)
            {
                const unsigned char d = i + k < s.size() ? static_cast<unsigned char>(s[i + k]) : 0;
                if ((d & 0xC0) != 0x80)
                {
                    good = false;
                    break;
                }
                v = (v << 6) | (d & 0x3F);
            }
            out.push_back(good ? v : 0xFFFD);
            i += good ? n + 1 : std::max<std::size_t>(1, k - (n ? 0 : 0));
        }
        return out;
    }

    std::string encode(char32_t c)
    {
        std::string o;
        const auto put = [&o](char32_t v) { o.push_back(static_cast<char>(v)); };
        if (c < 0x80) put(c);
        else if (c < 0x800) { put(0xC0 | (c >> 6)); put(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) { put(0xE0 | (c >> 12)); put(0x80 | ((c >> 6) & 0x3F)); put(0x80 | (c & 0x3F)); }
        else { put(0xF0 | (c >> 18)); put(0x80 | ((c >> 12) & 0x3F)); put(0x80 | ((c >> 6) & 0x3F)); put(0x80 | (c & 0x3F)); }
        return o;
    }

    std::string encode(const std::u32string& s)
    {
        std::string o;
        o.reserve(s.size() * 2);
        for (char32_t c : s) o += encode(c);
        return o;
    }

    char32_t lower(char32_t c)
    {
        if (c >= U'A' && c <= U'Z') return c + 32;
        if (c < 0xC0) return c;
        if (c <= 0xDE) return c == 0xD7 ? c : c + 32;
        if (c >= 0x100 && c <= 0x17F)
        {
            if (c == 0x178) return 0xFF;
            if (c == 0x130 || c == 0x131 || c == 0x138 || c == 0x149 || c == 0x17F) return c;
            const bool odd = (c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E);
            return odd ? ((c & 1) ? c + 1 : c) : ((c & 1) ? c : c + 1);
        }
        if (c >= 0x391 && c <= 0x3A9) return c + 32;
        if (c >= 0x410 && c <= 0x42F) return c + 32;
        if (c >= 0x400 && c <= 0x40F) return c + 80;
        if (c == 0x490) return 0x491;
        return c;
    }

    std::u32string lower(std::u32string s)
    {
        for (char32_t& c : s) c = lower(c);
        return s;
    }

    bool is_letter(char32_t c)
    {
        return (c >= U'a' && c <= U'z') || (c >= U'A' && c <= U'Z') || (c >= 0xC0 && c <= 0x24F && c != 0xD7 && c != 0xF7) ||
               (c >= 0x300 && c <= 0x36F) || (c >= 0x370 && c <= 0x3FF && c != 0x37E) || (c >= 0x400 && c <= 0x52F) ||
               (c >= 0x5D0 && c <= 0x5EA) || (c >= 0x620 && c <= 0x64A) || (c >= 0x900 && c <= 0x0DFF) || (c >= 0x10A0 && c <= 0x10FF) ||
               (c >= 0x1E00 && c <= 0x1FFF) || (c >= 0x3040 && c <= 0x30FF) || (c >= 0x4E00 && c <= 0x9FFF) || (c >= 0xAC00 && c <= 0xD7A3);
    }

    bool is_upper(char32_t c) { return lower(c) != c; }

    const Language* language_of(Accent a)
    {
        switch (a)
        {
        case Accent::EnglishUS:
        case Accent::EnglishGB:
        case Accent::EnglishRP: return &english(a);
        case Accent::SpanishES:
        case Accent::SpanishLA: return &spanish(a);
        default: return nullptr;
        }
    }

    namespace
    {
        constexpr std::size_t kLongSentence = 420; // phones: longer sentences are cut at a comma or a word

        // accented vowels written as letter + combining mark -> one letter
        char32_t compose(char32_t base, char32_t mark)
        {
            static const struct { char32_t b, m, r; } kTable[] = {
                {U'a', 0x301, 0xE1}, {U'e', 0x301, 0xE9}, {U'i', 0x301, 0xED}, {U'o', 0x301, 0xF3}, {U'u', 0x301, 0xFA},
                {U'A', 0x301, 0xC1}, {U'E', 0x301, 0xC9}, {U'I', 0x301, 0xCD}, {U'O', 0x301, 0xD3}, {U'U', 0x301, 0xDA},
                {U'n', 0x303, 0xF1}, {U'N', 0x303, 0xD1}, {U'u', 0x308, 0xFC}, {U'U', 0x308, 0xDC}, {U'c', 0x327, 0xE7}};
            for (const auto& t : kTable)
                if (t.b == base && t.m == mark) return t.r;
            return 0;
        }

        int strength(char32_t c)
        {
            switch (c)
            {
            case U',': return 1;
            case U':':
            case U';': return 2;
            case U'.': return 3;
            case U'!': return 4;
            case U'?': return 5;
            default: return 0;
            }
        }

        bool is_currency(char32_t c) { return c == U'$' || c == 0x20AC || c == 0xA3 || c == 0xA5; }

        class Reader
        {
        public:
            Reader(std::string_view utf8, Accent accent, const UserDictionary* user) : user_(user), accent_(accent), lang_(language_of(accent))
            {
                // combining accents are folded, but every character remembers its place
                const std::u32string all = decode(utf8);
                for (std::size_t i = 0; i < all.size(); ++i)
                {
                    const char32_t c = all[i];
                    const char32_t both = t_.empty() || accent_ == Accent::Letters ? 0 : compose(t_.back(), c);
                    if (both) t_.back() = both;
                    else
                    {
                        t_.push_back(c == 0x2019 || c == 0x2018 || c == 0x02BC ? U'\'' : c);
                        place_.push_back(static_cast<std::int32_t>(i));
                    }
                }
                place_.push_back(static_cast<std::int32_t>(all.size()));
                int up = 0, low = 0;
                for (char32_t c : t_)
                {
                    if (!is_letter(c)) continue;
                    if (is_upper(c)) ++up;
                    else ++low;
                }
                shouting_ = up > 3 && low * 4 < up; // the whole text is in capitals ("GAME OVER")
            }

            Script run()
            {
                if (accent_ == Accent::Letters) letters();
                else
                    while (i_ < t_.size()) step();
                end_sentence(-1);
                return std::move(script_);
            }

        private:
            char32_t at(std::size_t i) const { return i < t_.size() ? t_[i] : 0; }

            std::int32_t add_word(std::size_t b, std::size_t e)
            {
                Word w;
                w.begin = place_[b];
                w.end = e > b ? place_[e - 1] + 1 : place_[b];
                if (e < t_.size() && is_letter(t_[e - 1]) && place_[e] == w.end + 1) ++w.end; // a folded accent belongs to its letter
                w.text = encode(t_.substr(b, e - b));
                script_.words.push_back(std::move(w));
                return static_cast<std::int32_t>(script_.words.size()) - 1;
            }

            void say(const std::u32string& w, std::int32_t word, bool caps = false)
            {
                SpokenWord s;
                s.written = w;
                s.word = word;
                s.caps = caps;
                now_.push_back(std::move(s));
            }

            void say(const std::vector<std::u32string>& ws, std::int32_t word)
            {
                for (const auto& w : ws) say(w, word);
            }

            void mark(char32_t c)
            {
                if (now_.empty()) return;
                char32_t& a = now_.back().after;
                if (strength(c) > strength(a)) a = c;
            }

            void end_sentence(double pause)
            {
                if (now_.empty())
                {
                    if (pause > 0 && !script_.sentences.empty())
                    {
                        double& p = script_.sentences.back().pause;
                        p = std::max(p, 0.0) + pause;
                    }
                    return;
                }
                Sentence s;
                if (lang_) lang_->speak(now_, user_, s);
                else plain(s);
                if (!s.phones.empty())
                {
                    // a voice expects a closing mark; without one the last word is cut short
                    const char32_t last = now_.back().after;
                    s.phones.push_back(last ? last : U'.');
                    s.word.push_back(-1);
                    s.pause = pause;
                    cut(std::move(s));
                }
                now_.clear();
            }

            // Only the user's dictionary and raw phonemes: languages without rules of their own
            void plain(Sentence& s)
            {
                for (std::size_t k = 0; k < now_.size(); ++k)
                {
                    const SpokenWord& w = now_[k];
                    std::u32string p = w.raw;
                    if (p.empty() && user_)
                    {
                        const auto it = user_->find(encode(lower(w.written)));
                        if (it != user_->end()) p = it->second;
                    }
                    if (p.empty())
                    {
                        script_.unknown.push_back(encode(w.written));
                        continue;
                    }
                    if (!s.phones.empty())
                    {
                        s.phones.push_back(U' ');
                        s.word.push_back(-1);
                    }
                    for (char32_t c : p)
                    {
                        s.phones.push_back(c);
                        s.word.push_back(w.word);
                    }
                    if (w.after && k + 1 < now_.size())
                    {
                        s.phones.push_back(w.after);
                        s.word.push_back(-1);
                    }
                }
            }

            void cut(Sentence s)
            {
                while (s.phones.size() > kLongSentence)
                {
                    std::size_t best = 0, space = 0;
                    for (std::size_t k = kLongSentence; k > kLongSentence / 3; --k)
                    {
                        if (s.phones[k] != U' ') continue;
                        if (!space) space = k;
                        if (strength(s.phones[k - 1]) > 0)
                        {
                            best = k;
                            break;
                        }
                    }
                    if (!best) best = space ? space : kLongSentence;
                    Sentence head;
                    head.phones = s.phones.substr(0, best);
                    head.word.assign(s.word.begin(), s.word.begin() + static_cast<std::ptrdiff_t>(best));
                    head.pause = 0;
                    if (strength(head.phones.back()) == 0)
                    {
                        head.phones.push_back(U',');
                        head.word.push_back(-1);
                    }
                    const std::size_t skip = s.phones[best] == U' ' ? best + 1 : best;
                    s.phones.erase(0, skip);
                    s.word.erase(s.word.begin(), s.word.begin() + static_cast<std::ptrdiff_t>(skip));
                    script_.sentences.push_back(std::move(head));
                }
                if (!s.phones.empty()) script_.sentences.push_back(std::move(s));
            }

            // Voices trained on letters: the text itself, sentence by sentence
            void letters()
            {
                Sentence s;
                std::size_t i = 0;
                while (i < t_.size())
                {
                    if (is_space(t_[i]))
                    {
                        if (!s.phones.empty() && s.phones.back() != U' ')
                        {
                            s.phones.push_back(U' ');
                            s.word.push_back(-1);
                        }
                        ++i;
                        continue;
                    }
                    std::int32_t word = -1;
                    std::size_t j = i + 1;
                    if (is_letter(t_[i]) || is_digit(t_[i]))
                    {
                        while (j < t_.size() && (is_letter(t_[j]) || is_digit(t_[j]) || (t_[j] == U'\'' && is_letter(at(j + 1))))) ++j;
                        word = add_word(i, j);
                    }
                    for (; i < j; ++i)
                    {
                        s.phones.push_back(lower(t_[i]));
                        s.word.push_back(word);
                    }
                    const char32_t c = t_[j - 1];
                    if ((c == U'.' || c == U'!' || c == U'?' || c == 0x2026) && (j == t_.size() || is_space(t_[j])))
                    {
                        cut(std::move(s));
                        s = Sentence();
                    }
                }
                while (!s.phones.empty() && s.phones.back() == U' ')
                {
                    s.phones.pop_back();
                    s.word.pop_back();
                }
                if (!s.phones.empty()) cut(std::move(s));
            }

            void step()
            {
                const char32_t c = t_[i_];
                if (c == U'[' && at(i_ + 1) == U'[' && command()) return;
                if (c == U'\n')
                {
                    // an empty line ends a sentence, a single line break is a space
                    std::size_t j = i_ + 1;
                    while (is_space(at(j)) && at(j) != U'\n') ++j;
                    if (at(j) == U'\n') end_sentence(-1);
                    i_ = j;
                }
                else if (is_space(c)) ++i_;
                else if (is_digit(c)) number();
                else if (is_letter(c)) word();
                else mark_or_symbol(c);
            }

            // [[fˈoʊniːmz]] and [[pause 0.5]]
            bool command()
            {
                std::size_t e = i_ + 2;
                while (e < t_.size() && !(t_[e] == U']' && at(e + 1) == U']')) ++e;
                if (e >= t_.size()) return false;
                std::u32string in = t_.substr(i_ + 2, e - i_ - 2);
                while (!in.empty() && is_space(in.front())) in.erase(0, 1);
                while (!in.empty() && is_space(in.back())) in.pop_back();
                if (in == U"pause" || in.rfind(U"pause ", 0) == 0)
                {
                    double v = 0, scale = 1;
                    bool dot = false, any = false;
                    for (std::size_t k = 5; k < in.size(); ++k)
                    {
                        if (is_digit(in[k]))
                        {
                            any = true;
                            if (dot) v += static_cast<double>(in[k] - U'0') * (scale /= 10);
                            else v = v * 10 + static_cast<double>(in[k] - U'0');
                        }
                        else if (in[k] == U'.') dot = true;
                    }
                    if (!now_.empty() && now_.back().after == 0) now_.back().after = U',';
                    end_sentence(any ? std::min(v, 60.0) : 0.5);
                }
                else if (!in.empty())
                {
                    const std::int32_t id = add_word(i_, e + 2);
                    std::size_t b = 0;
                    while (b < in.size())
                    {
                        const std::size_t f = std::min(in.find(U' ', b), in.size());
                        if (f > b)
                        {
                            SpokenWord w;
                            w.raw = in.substr(b, f - b);
                            w.word = id;
                            now_.push_back(std::move(w));
                        }
                        b = f + 1;
                    }
                }
                i_ = e + 2;
                return true;
            }

            void word()
            {
                std::size_t j = i_;
                while (j < t_.size() && (is_letter(t_[j]) || (t_[j] == U'\'' && is_letter(at(j + 1))))) ++j;
                const std::size_t b = i_;
                const std::u32string raw = t_.substr(b, j - b), low = lower(raw);
                i_ = j;
                if (!lang_)
                {
                    say(raw, add_word(b, j));
                    return;
                }
                const bool mine = user_ && user_->count(encode(low));
                // e.g.  i.e.  U.S.A.
                if (!mine && at(j) == U'.' && raw.size() == 1 && is_letter(at(j + 1)))
                {
                    std::size_t k = j;
                    std::u32string initials = raw;
                    while (at(k) == U'.' && is_letter(at(k + 1)) && !is_letter(at(k + 2)))
                    {
                        initials.push_back(t_[k + 1]);
                        k += 2;
                    }
                    if (initials.size() > 1)
                    {
                        if (at(k) == U'.') ++k;
                        const std::int32_t id = add_word(b, k);
                        const std::u32string full = lang_->abbreviation(lower(initials));
                        if (!full.empty()) words(full, id);
                        else say(initials, id, true);
                        i_ = k;
                        if (t_[k - 1] == U'.' && full.empty() && ends_here(k))
                        {
                            mark(U'.');
                            end_sentence(-1);
                        }
                        return;
                    }
                }
                if (!mine && at(j) == U'.')
                {
                    std::u32string full = lang_->abbreviation(low);
                    if (!full.empty())
                    {
                        // Baker St. is a street, St. George a saint
                        std::size_t p = b;
                        while (p > 0 && t_[p - 1] == U' ') --p;
                        const bool name_before = p > 0 && p < b && is_letter(t_[p - 1]);
                        std::size_t q = p;
                        while (q > 0 && is_letter(t_[q - 1])) --q;
                        const bool street = full == U"saint" && name_before && is_upper(t_[q]);
                        if (street) full = U"street";
                        words(full, add_word(b, j + 1));
                        i_ = j + 1;
                        // titles stand before a name, the others can end a sentence
                        const bool ends = street || low == U"etc" || low == U"inc" || low == U"jr" || low == U"uds" || low == U"ud";
                        if (i_ >= t_.size() || (ends && ends_here(i_)))
                        {
                            mark(U'.');
                            end_sentence(-1);
                        }
                        return;
                    }
                    if (raw.size() == 1 && is_upper(raw[0]) && raw[0] != U'I' && at(j + 1) == U' ' && is_upper(at(j + 2)))
                    {
                        say(raw, add_word(b, j + 1), true); // J. Smith
                        i_ = j + 1;
                        return;
                    }
                }
                // GameMaker, playerOne: split where a capital follows a small letter
                if (!mine && !lang_->knows(low))
                {
                    std::size_t from = 0;
                    for (std::size_t k = 1; k < raw.size(); ++k)
                    {
                        if (is_upper(raw[k]) && is_letter(raw[k - 1]) && !is_upper(raw[k - 1]) && k - from >= 2)
                        {
                            one_word(raw.substr(from, k - from), b + from, b + k);
                            from = k;
                        }
                    }
                    if (from)
                    {
                        one_word(raw.substr(from), b + from, j);
                        return;
                    }
                }
                one_word(raw, b, j);
            }

            void one_word(const std::u32string& raw, std::size_t b, std::size_t e)
            {
                bool caps = raw.size() > 1 && !shouting_;
                for (char32_t c : raw) caps = caps && (is_upper(c) || c == U'\'');
                say(caps ? raw : lower(raw), add_word(b, e), caps);
            }

            void words(const std::u32string& s, std::int32_t id)
            {
                std::size_t b = 0;
                while (b < s.size())
                {
                    const std::size_t f = std::min(s.find(U' ', b), s.size());
                    if (f > b) say(s.substr(b, f - b), id);
                    b = f + 1;
                }
            }

            std::u32string next_word(std::size_t i) const
            {
                while (i < t_.size() && is_space(t_[i])) ++i;
                std::size_t j = i;
                while (j < t_.size() && is_letter(t_[j])) ++j;
                return lower(t_.substr(i, j - i));
            }

            void number()
            {
                const std::size_t b = i_;
                std::size_t j = b;
                while (is_digit(at(j))) ++j;
                std::u32string digits = t_.substr(b, j - b);
                if (!lang_)
                {
                    say(digits, add_word(b, j));
                    i_ = j;
                    return;
                }
                const char32_t point = lang_->decimal_mark(), group = point == U'.' ? U',' : U'.';
                const char32_t before = b > 0 ? t_[b - 1] : 0;
                // 12:30
                if (digits.size() <= 2 && at(j) == U':' && is_digit(at(j + 1)) && is_digit(at(j + 2)) && !is_digit(at(j + 3)) && at(j + 3) != U':')
                {
                    const int h = std::stoi(encode(digits)), m = static_cast<int>((at(j + 1) - U'0') * 10 + (at(j + 2) - U'0'));
                    if (h < 25 && m < 60)
                    {
                        i_ = j + 3;
                        say(lang_->time(h, m), add_word(b, i_));
                        return;
                    }
                }
                // 1,500,000
                if (digits.size() <= 3)
                {
                    while (at(j) == group && is_digit(at(j + 1)) && is_digit(at(j + 2)) && is_digit(at(j + 3)) && !is_digit(at(j + 4)))
                    {
                        digits += t_.substr(j + 1, 3);
                        j += 4;
                    }
                }
                const bool grouped = t_.substr(b, j - b).find(group) != std::u32string::npos; // "1,250" is not a year
                std::u32string fraction;
                if ((at(j) == point || at(j) == U'.') && is_digit(at(j + 1)))
                {
                    std::size_t k = j + 1;
                    while (is_digit(at(k))) ++k;
                    // versions and addresses (1.2.3) are read as separate numbers
                    if (!(at(k) == t_[j] && is_digit(at(k + 1))) && !(before == t_[j] && b > 1 && is_digit(at(b - 2))))
                    {
                        fraction = t_.substr(j + 1, k - j - 1);
                        j = k;
                    }
                }
                // $5  5€
                char32_t sign = is_currency(before) ? before : 0;
                std::size_t end = j;
                if (!sign && is_currency(at(j)) && !is_digit(at(j + 1)))
                {
                    sign = at(j);
                    end = j + 1;
                }
                else if (!sign && at(j) == U' ' && is_currency(at(j + 1)) && !is_digit(at(j + 2)))
                {
                    sign = at(j + 1);
                    end = j + 2;
                }
                if (sign)
                {
                    say(lang_->money(digits, fraction, sign), add_word(is_currency(before) ? b - 1 : b, end));
                    i_ = end;
                    return;
                }
                // 1st, 5km, 3d
                std::size_t k = j;
                while (is_letter(at(k)) || at(k) == 0xBA || at(k) == 0xAA) ++k;
                const std::u32string tail = t_.substr(j, k - j);
                const bool minus = (before == U'-' || before == 0x2212) && (b == 1 || is_space(at(b - 2)) || at(b - 2) == U'(');
                std::vector<std::u32string> unit;
                std::u32string next = lower(tail);
                std::size_t after = k;
                if (tail.empty())
                {
                    next = next_word(j);
                    std::size_t u = j;
                    while (at(u) == U' ') ++u;
                    std::size_t v = u;
                    while (is_letter(at(v)) || (at(v) == U'/' && v > u && is_letter(at(v + 1)))) ++v;
                    if (v > u && v - u <= 4 && !is_digit(at(v)))
                    {
                        unit = lang_->unit(t_.substr(u, v - u), digits == U"1" && fraction.empty());
                        if (!unit.empty()) after = v;
                    }
                }
                else unit = lang_->unit(tail, digits == U"1" && fraction.empty());
                const std::int32_t id = add_word(b, after);
                if (minus) say(lang_->symbol(0x2212), id);
                if (!tail.empty() && fraction.empty() && lang_->is_ordinal_suffix(lower(tail)))
                {
                    say(lang_->ordinal(digits), id);
                    i_ = k;
                    return;
                }
                say(lang_->number(fraction.empty() ? digits : digits + U"." + fraction, unit.empty() ? next : unit[0], grouped ? U'#' : before), id);
                if (!unit.empty()) say(unit, id);
                else if (!tail.empty()) say(tail.size() <= 2 ? tail : lower(tail), id, tail.size() <= 2);
                i_ = after;
            }

            // After a full stop: does the sentence end here?
            bool ends_here(std::size_t i) const
            {
                while (closes(at(i))) ++i;
                if (i >= t_.size()) return true;
                if (!is_space(t_[i])) return false;
                while (i < t_.size() && is_space(t_[i])) ++i;
                return i >= t_.size() || !is_letter(t_[i]) || is_upper(t_[i]) || t_[i] > 0x24F;
            }

            static bool closes(char32_t c) { return c == U'"' || c == U'\'' || c == U')' || c == 0x201D || c == 0xBB; }

            void mark_or_symbol(char32_t c)
            {
                ++i_;
                switch (c)
                {
                case U'.':
                case U'!':
                case U'?':
                case 0x2026: // ...
                case 0x3002:
                case 0xFF01:
                case 0xFF1F:
                {
                    char32_t m = c == 0xFF01 ? U'!' : c == 0xFF1F ? U'?' : c == 0x3002 || c == 0x2026 ? U'.' : c;
                    bool dots = c == 0x2026;
                    while (at(i_) == U'.' || at(i_) == U'!' || at(i_) == U'?' || at(i_) == 0x2026)
                    {
                        if (at(i_) == U'.' && c == U'.') dots = true;
                        if (strength(at(i_)) > strength(m)) m = at(i_);
                        ++i_;
                    }
                    if (!ends_here(i_))
                    {
                        if (dots) mark(U','); // "well... maybe"
                        else if (m != U'.' || is_space(at(i_))) mark(m);
                        return;
                    }
                    mark(m);
                    while (closes(at(i_))) ++i_;
                    end_sentence(-1);
                    return;
                }
                case U',':
                case 0xFF0C:
                case 0x3001: mark(U','); return;
                case U';':
                case U':': mark(c); return;
                case 0x2014: mark(U','); return; // long dash
                case 0x2013:
                case U'-':
                    if (is_space(at(i_)) || at(i_) == U'-')
                    {
                        while (at(i_) == U'-') ++i_;
                        mark(U',');
                    }
                    return;
                case U'(':
                case U'[':
                case U'{': mark(U','); return;
                case U')':
                case U']':
                case U'}':
                    if (is_space(at(i_))) mark(U',');
                    return;
                case U'*':
                case U'_':
                case U'~':
                case U'^':
                case U'|':
                case U'\\':
                case U'<':
                case U'>':
                case U'"':
                case U'\'':
                case U'`': return;
                default: break;
                }
                if (!lang_ || (is_currency(c) && is_digit(at(i_)))) return; // number() reads the currency
                const std::vector<std::u32string> w = lang_->symbol(c);
                if (!w.empty()) say(w, add_word(i_ - 1, i_));
            }

            const UserDictionary* user_;
            Accent accent_;
            const Language* lang_;
            std::u32string t_;
            std::vector<std::int32_t> place_;
            bool shouting_ = false;
            std::size_t i_ = 0;
            std::vector<SpokenWord> now_;
            Script script_;
        };
    }

    Script phonemize(std::string_view text, Accent accent, const UserDictionary* user) { return Reader(text, accent, user).run(); }
}
