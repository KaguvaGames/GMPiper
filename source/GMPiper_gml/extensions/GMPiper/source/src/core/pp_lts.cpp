// The packed CMUdict and the letter-to-sound model made by tools/g2p/train_g2p.py
#include "pp_text.h"

#include "pp_en_data.h"

#include <algorithm>
#include <cstring>

namespace gpp
{
    namespace
    {
        std::uint32_t u32(const std::uint8_t* p)
        {
            std::uint32_t v;
            std::memcpy(&v, p, 4);
            return v;
        }

        struct Level
        {
            std::uint32_t size = 0;
            const std::uint16_t* id = nullptr;
            const std::uint8_t* logp = nullptr;
            const std::uint8_t* backoff = nullptr;
            const std::uint32_t* child = nullptr;
        };

        struct Lts
        {
            static constexpr int kMaxOrder = 8;
            std::uint32_t pairs = 0;
            const std::uint8_t* pair = nullptr; // letters[2], phones[2]
            int order = 0;
            Level level[kMaxOrder];
            std::vector<std::uint16_t> by_letter[128]; // pairs whose first letter it is

            Lts()
            {
                const auto* base = reinterpret_cast<const std::uint8_t*>(kEnglishLts);
                const std::uint8_t* p = base;
                pairs = u32(p);
                pair = p + 4;
                p += 4 + pairs * 4;
                order = static_cast<int>(u32(p));
                const std::uint8_t* sizes = p + 4;
                p += 4 + order * 4;
                const auto align = [&] { while ((p - base) & 3) ++p; };
                for (int k = 0; k < order; ++k)
                {
                    Level& l = level[k];
                    l.size = u32(sizes + k * 4);
                    l.id = reinterpret_cast<const std::uint16_t*>(p);
                    p += l.size * 2;
                    align();
                    l.logp = p;
                    p += l.size;
                    if (k + 1 < order)
                    {
                        l.backoff = p;
                        p += l.size;
                        align();
                        l.child = reinterpret_cast<const std::uint32_t*>(p);
                        p += (l.size + 1) * 4;
                    }
                    align();
                }
                for (std::uint32_t i = 0; i < pairs; ++i)
                    if (pair[i * 4] < 128) by_letter[pair[i * 4]].push_back(static_cast<std::uint16_t>(i + 2));
            }

            static float value(std::uint8_t q) { return (60.0f - static_cast<float>(q)) / 14.0f; }

            // Walks the trie along g[0..n). Returns the index on level n-1, or -1
            std::int64_t find(const std::uint16_t* g, int n) const
            {
                std::uint32_t lo = 0, hi = level[0].size, at = 0;
                for (int k = 0; k < n; ++k)
                {
                    const std::uint16_t* a = level[k].id;
                    const std::uint16_t* e = std::lower_bound(a + lo, a + hi, g[k]);
                    if (e == a + hi || *e != g[k]) return -1;
                    at = static_cast<std::uint32_t>(e - a);
                    if (k + 1 < n)
                    {
                        lo = level[k].child[at];
                        hi = level[k].child[at + 1];
                    }
                }
                return at;
            }

            // log p(last | the ones before)
            float score(const std::uint16_t* g, int n) const
            {
                float s = 0;
                for (;;)
                {
                    const std::int64_t i = find(g, n);
                    if (i >= 0) return s + value(level[n - 1].logp[i]);
                    if (n == 1) return s - 15.0f;
                    const std::int64_t c = find(g, n - 1);
                    if (c >= 0) s += value(level[n - 2].backoff[c]);
                    ++g;
                    --n;
                }
            }
        };

        const Lts& lts()
        {
            static const Lts model;
            return model;
        }

        struct Path
        {
            float score = 0;
            std::uint16_t history[Lts::kMaxOrder] = {};
            int length = 0;
            std::vector<std::uint8_t> phones;
        };
    }

    bool dict_find(std::string_view word, std::vector<std::uint8_t>& phones)
    {
        const auto* base = reinterpret_cast<const std::uint8_t*>(kEnglishDict);
        const std::uint32_t count = u32(base), blocks = u32(base + 4);
        const std::uint8_t* offsets = base + 8;
        const std::uint8_t* data = offsets + blocks * 4;
        // the first word of a block is stored whole
        std::uint32_t lo = 0, hi = blocks;
        while (hi - lo > 1)
        {
            const std::uint32_t mid = (lo + hi) / 2;
            const std::uint8_t* p = data + u32(offsets + mid * 4);
            if (std::string_view(reinterpret_cast<const char*>(p + 2), p[1]) <= word) lo = mid;
            else hi = mid;
        }
        const std::uint8_t* p = data + u32(offsets + lo * 4);
        std::string w;
        const std::uint32_t n = std::min<std::uint32_t>(32, count - lo * 32);
        for (std::uint32_t i = 0; i < n; ++i)
        {
            w.resize(p[0]);
            w.append(reinterpret_cast<const char*>(p + 2), p[1]);
            p += 2 + p[1];
            if (w == word)
            {
                phones.assign(p + 1, p + 1 + p[0]);
                return true;
            }
            if (w > word) return false;
            p += 1 + p[0];
        }
        return false;
    }

    std::vector<std::uint8_t> letters_to_sound(std::string_view word)
    {
        const Lts& m = lts();
        constexpr std::size_t kBeam = 12;
        std::vector<std::vector<Path>> at(word.size() + 1);
        at[0].emplace_back();
        at[0][0].length = 1; // history = <s>
        for (std::size_t i = 0; i < word.size(); ++i)
        {
            auto& here = at[i];
            std::sort(here.begin(), here.end(), [](const Path& a, const Path& b) { return a.score > b.score; });
            if (here.size() > kBeam) here.resize(kBeam);
            const unsigned char c = static_cast<unsigned char>(word[i]);
            if (c >= 128 || m.by_letter[c].empty())
            {
                // not a letter of the model: skip it
                for (Path& p : here) at[i + 1].push_back(p);
                continue;
            }
            for (const Path& p : here)
            {
                for (std::uint16_t g : m.by_letter[c])
                {
                    const std::uint8_t* d = m.pair + (g - 2) * 4;
                    const std::size_t next = i + (d[1] ? 2 : 1);
                    if (next > word.size() || (d[1] && d[1] != static_cast<std::uint8_t>(word[i + 1]))) continue;
                    Path q = p;
                    if (q.length == m.order)
                    {
                        std::memmove(q.history, q.history + 1, sizeof(q.history[0]) * static_cast<std::size_t>(m.order - 1));
                        --q.length;
                    }
                    q.history[q.length++] = g;
                    q.score += m.score(q.history, q.length);
                    if (d[2]) q.phones.push_back(d[2]);
                    if (d[3]) q.phones.push_back(d[3]);
                    if (q.length == m.order)
                    {
                        std::memmove(q.history, q.history + 1, sizeof(q.history[0]) * static_cast<std::size_t>(m.order - 1));
                        --q.length;
                    }
                    // one path per history
                    bool merged = false;
                    for (Path& o : at[next])
                    {
                        if (o.length == q.length && std::equal(o.history, o.history + o.length, q.history))
                        {
                            if (o.score < q.score) o = q;
                            merged = true;
                            break;
                        }
                    }
                    if (!merged) at[next].push_back(std::move(q));
                }
            }
        }
        Path* best = nullptr;
        float top = 0;
        for (Path& p : at[word.size()])
        {
            std::uint16_t h[Lts::kMaxOrder + 1];
            std::copy(p.history, p.history + p.length, h);
            h[p.length] = 1; // </s>
            const float s = p.score + m.score(h, p.length + 1);
            if (!best || s > top)
            {
                best = &p;
                top = s;
            }
        }
        return best ? best->phones : std::vector<std::uint8_t>();
    }
}
