#include "pp_json.h"

#include <cstdint>
#include <cstdlib>

namespace gpp
{
    const Json* Json::find(std::string_view name) const
    {
        for (const auto& m : members)
            if (m.first == name) return &m.second;
        return nullptr;
    }
    double Json::number_or(std::string_view name, double other) const
    {
        const Json* j = find(name);
        return j && j->type == Type::Number ? j->number : other;
    }
    std::string Json::string_or(std::string_view name, const char* other) const
    {
        const Json* j = find(name);
        return j && j->type == Type::String ? j->text : std::string(other);
    }

    namespace
    {
        class Reader
        {
        public:
            explicit Reader(std::string_view t) : t_(t) {}
            bool run(Json& j)
            {
                if (t_.substr(0, 3) == "\xEF\xBB\xBF") i_ = 3;
                if (!value(j, 0)) return false;
                space();
                return i_ == t_.size();
            }

        private:
            char at() const { return i_ < t_.size() ? t_[i_] : '\0'; }
            void space()
            {
                while (i_ < t_.size() && (t_[i_] == ' ' || t_[i_] == '\t' || t_[i_] == '\n' || t_[i_] == '\r')) ++i_;
            }
            bool word(std::string_view w)
            {
                if (t_.substr(i_, w.size()) != w) return false;
                i_ += w.size();
                return true;
            }
            bool value(Json& j, int depth)
            {
                if (depth > 64) return false;
                space();
                switch (at())
                {
                case '{':
                    j.type = Json::Type::Object;
                    ++i_;
                    space();
                    if (at() == '}') { ++i_; return true; }
                    for (;;)
                    {
                        space();
                        j.members.emplace_back();
                        if (!string(j.members.back().first)) return false;
                        space();
                        if (at() != ':') return false;
                        ++i_;
                        if (!value(j.members.back().second, depth + 1)) return false;
                        space();
                        if (at() == ',') { ++i_; continue; }
                        if (at() != '}') return false;
                        ++i_;
                        return true;
                    }
                case '[':
                    j.type = Json::Type::Array;
                    ++i_;
                    space();
                    if (at() == ']') { ++i_; return true; }
                    for (;;)
                    {
                        j.items.emplace_back();
                        if (!value(j.items.back(), depth + 1)) return false;
                        space();
                        if (at() == ',') { ++i_; continue; }
                        if (at() != ']') return false;
                        ++i_;
                        return true;
                    }
                case '"': j.type = Json::Type::String; return string(j.text);
                case 't': j.type = Json::Type::Bool; j.flag = true; return word("true");
                case 'f': j.type = Json::Type::Bool; return word("false");
                case 'n': return word("null");
                default: return number(j);
                }
            }
            // Not strtod: it follows the system's decimal mark
            bool number(Json& j)
            {
                j.type = Json::Type::Number;
                bool minus = false, any = false;
                if (at() == '-') { minus = true; ++i_; }
                double v = 0;
                while (at() >= '0' && at() <= '9') { v = v * 10 + (at() - '0'); ++i_; any = true; }
                if (at() == '.')
                {
                    ++i_;
                    double f = 0.1;
                    while (at() >= '0' && at() <= '9') { v += (at() - '0') * f; f *= 0.1; ++i_; any = true; }
                }
                if (any && (at() == 'e' || at() == 'E'))
                {
                    ++i_;
                    bool down = false;
                    if (at() == '+' || at() == '-') { down = at() == '-'; ++i_; }
                    int e = 0;
                    while (at() >= '0' && at() <= '9') { if (e < 400) e = e * 10 + (at() - '0'); ++i_; }
                    for (; e > 0; --e) v = down ? v / 10 : v * 10;
                }
                j.number = minus ? -v : v;
                return any;
            }
            bool hex(std::uint32_t& v)
            {
                v = 0;
                for (int k = 0; k < 4; ++k, ++i_)
                {
                    const char c = at();
                    v <<= 4;
                    if (c >= '0' && c <= '9') v |= static_cast<std::uint32_t>(c - '0');
                    else if (c >= 'a' && c <= 'f') v |= static_cast<std::uint32_t>(c - 'a' + 10);
                    else if (c >= 'A' && c <= 'F') v |= static_cast<std::uint32_t>(c - 'A' + 10);
                    else return false;
                }
                return true;
            }
            static void put(std::string& s, std::uint32_t c)
            {
                const auto b = [&s](std::uint32_t x) { s.push_back(static_cast<char>(x)); };
                if (c < 0x80) b(c);
                else if (c < 0x800) { b(0xC0 | (c >> 6)); b(0x80 | (c & 63)); }
                else if (c < 0x10000) { b(0xE0 | (c >> 12)); b(0x80 | ((c >> 6) & 63)); b(0x80 | (c & 63)); }
                else { b(0xF0 | (c >> 18)); b(0x80 | ((c >> 12) & 63)); b(0x80 | ((c >> 6) & 63)); b(0x80 | (c & 63)); }
            }
            bool string(std::string& s)
            {
                if (at() != '"') return false;
                ++i_;
                while (i_ < t_.size())
                {
                    const char c = t_[i_++];
                    if (c == '"') return true;
                    if (c != '\\') { s.push_back(c); continue; }
                    const char e = at();
                    ++i_;
                    switch (e)
                    {
                    case 'n': s.push_back('\n'); break;
                    case 't': s.push_back('\t'); break;
                    case 'r': s.push_back('\r'); break;
                    case 'b': s.push_back('\b'); break;
                    case 'f': s.push_back('\f'); break;
                    case '"': case '\\': case '/': s.push_back(e); break;
                    case 'u':
                    {
                        std::uint32_t v = 0, w = 0;
                        if (!hex(v)) return false;
                        if (v >= 0xD800 && v < 0xDC00 && word("\\u"))
                        {
                            if (!hex(w)) return false;
                            v = 0x10000 + ((v - 0xD800) << 10) + ((w - 0xDC00) & 0x3FF);
                        }
                        put(s, v);
                        break;
                    }
                    default: return false;
                    }
                }
                return false;
            }
            std::string_view t_;
            std::size_t i_ = 0;
        };
    }

    bool parse_json(std::string_view text, Json& out)
    {
        out = Json();
        return Reader(text).run(out);
    }
}
