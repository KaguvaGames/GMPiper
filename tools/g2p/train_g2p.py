"""Makes the English pronunciation data of GMPiper from CMUdict (no other source is used):

    python3 tools/g2p/train_g2p.py cmudict.dict out_folder [--eval]

  en_dict.bin  the dictionary, packed (sorted, front coded, one byte per ARPABET phone)
  en_lts.bin   a letter-to-sound model for words that are not in it: letters and phones are aligned with EM, and a
               pruned Kneser-Ney n-gram is counted over the aligned pairs ("graphones"). pp_lts.cpp decodes it.
--eval holds 5% of the words back and prints how many the model gets right.
tools/g2p/embed.py turns the two files into C++ arrays. Needs only Python 3.8+. CMUdict's licence: LICENSING.md."""
import collections, math, random, re, struct, sys

VOWELS = "AA AE AH AO AW AY EH ER EY IH IY OW OY UH UW".split()
CONSONANTS = "B CH D DH F G HH JH K L M N NG P R S SH T TH V W Y Z ZH".split()
# byte codes: 0 = none, 1..45 = vowel * 3 + stress, 46.. = consonants. pp_g2p_en.cpp has the same table
CODE = {}
for i, v in enumerate(VOWELS):
    for s in range(3):
        CODE[v + str(s)] = 1 + i * 3 + s
for i, c in enumerate(CONSONANTS):
    CODE[c] = 46 + i
ORDER = 6


def load(path):
    words = {}
    second = {}
    for line in open(path, encoding="utf-8"):
        line = line.split("#")[0].strip()
        if not line:
            continue
        w, *p = line.split()
        m = re.match(r"^(.*)\((\d)\)$", w)
        alt = m.group(1) if m else None
        w = alt or w
        if not re.match(r"^[a-z][a-z']*$", w):
            continue
        p = [CODE[x] for x in p]
        if alt:
            second.setdefault(w, p)
        else:
            words[w] = p
    return words, second


def align(words, iterations=7):
    """EM over segmentations into pairs: 1 letter -> 0, 1 or 2 phones, 2 letters -> 1 phone"""
    data = [(w, tuple(p)) for w, p in words.items() if len(p) <= 2 * len(w)]
    prob = None

    def arcs(w, p, i, j):
        yield w[i], ()
        if j < len(p):
            yield w[i], p[j:j + 1]
            if i + 1 < len(w):
                yield w[i:i + 2], p[j:j + 1]
        if j + 1 < len(p):
            yield w[i], p[j:j + 2]

    for it in range(iterations):
        count = collections.defaultdict(float)
        for w, p in data:
            n, m = len(w), len(p)
            f = [[0.0] * (m + 1) for _ in range(n + 1)]
            b = [[0.0] * (m + 1) for _ in range(n + 1)]
            f[0][0] = 1.0
            a = []
            for i in range(n):
                for j in range(max(0, m - 2 * (n - i)), min(m, 2 * i) + 1):
                    if f[i][j] == 0:
                        continue
                    for g in arcs(w, p, i, j):
                        q = (0.02 if not g[1] else 0.2) if prob is None else prob.get(g, 1e-9)
                        ni, nj = i + len(g[0]), j + len(g[1])
                        f[ni][nj] += f[i][j] * q
                        a.append((i, j, ni, nj, g, q))
            if f[n][m] == 0:
                continue
            b[n][m] = 1.0
            for i, j, ni, nj, g, q in reversed(a):
                b[i][j] += q * b[ni][nj]
            z = f[n][m]
            for i, j, ni, nj, g, q in a:
                count[g] += f[i][j] * q * b[ni][nj] / z
        total = sum(count.values())
        prob = {g: c / total for g, c in count.items() if c > 0.3}
        print("  alignment pass", it + 1, "pairs", len(prob), flush=True)
    out = []
    for w, p in data:
        n, m = len(w), len(p)
        best = [[(-1e30, None)] * (m + 1) for _ in range(n + 1)]
        best[0][0] = (0.0, None)
        for i in range(n):
            for j in range(m + 1):
                s = best[i][j][0]
                if s < -1e29:
                    continue
                for g in arcs(w, p, i, j):
                    q = prob.get(g)
                    if q is None:
                        continue
                    ni, nj = i + len(g[0]), j + len(g[1])
                    t = s + math.log(q)
                    if t > best[ni][nj][0]:
                        best[ni][nj] = (t, (i, j, g))
        if best[n][m][1] is None:
            continue
        seq, i, j = [], n, m
        while i or j:
            i, j, g = best[i][j][1]
            seq.append(g)
        out.append(seq[::-1])
    return out


def ngram(seqs, keep=2):
    """Kneser-Ney in backoff form. Returns {tuple: [log p, backoff]}; ids: 0 = <s>, 1 = </s>, 2.. = pairs"""
    vocab = collections.Counter(g for s in seqs for g in s)
    vocab = {g: i + 2 for i, (g, c) in enumerate(sorted(vocab.items(), key=lambda x: (-x[1], x[0]))) if c >= 3}
    ids = [[0] + [vocab[g] for g in s] + [1] for s in seqs if all(g in vocab for g in s)]
    raw = [collections.Counter() for _ in range(ORDER + 1)]
    for s in ids:
        for k in range(1, ORDER + 1):
            for i in range(len(s) - k + 1):
                raw[k][tuple(s[i:i + k])] += 1
    # continuation counts for the lower orders (n-grams that begin with <s> keep their real count)
    cnt = [None] * (ORDER + 1)
    cnt[ORDER] = raw[ORDER]
    for k in range(1, ORDER):
        c = collections.Counter()
        for g in raw[k + 1]:
            c[g[1:]] += 1
        for g, n in raw[k].items():
            if g[0] == 0:
                c[g] = n
        cnt[k] = c
    model = {}
    total = sum(n for g, n in cnt[1].items() if g != (0,))
    V = len(vocab) + 1
    for i in range(1, len(vocab) + 2):
        model[(i,)] = [(cnt[1].get((i,), 0) + 0.5) / (total + 0.5 * V), 1.0]
    model[(0,)] = [1e-9, 1.0]

    def p_of(g):
        bow = 1.0
        while True:
            if g in model:
                return bow * model[g][0]
            h = g[:-1]
            if h in model:
                bow *= model[h][1]
            g = g[1:]

    for k in range(2, ORDER + 1):
        ctx = collections.defaultdict(list)
        for g, n in cnt[k].items():
            ctx[g[:-1]].append((g, n))
        fresh = {}
        n1 = sum(1 for n in cnt[k].values() if n == 1)
        n2 = sum(1 for n in cnt[k].values() if n == 2)
        n3 = sum(1 for n in cnt[k].values() if n == 3)
        Y = n1 / (n1 + 2 * n2)
        D = [0, 1 - 2 * Y * n2 / max(1, n1), 2 - 3 * Y * n3 / max(1, n2), 2.2]
        for h, items in ctx.items():
            if h not in model:
                continue
            tot = sum(n for _, n in items)
            keepers = [(g, n) for g, n in items if k <= 3 or n >= keep]
            if not keepers:
                continue
            left = sum(D[min(n, 3)] for _, n in items) / tot
            mass = 0.0
            low = 0.0
            for g, n in keepers:
                lower = p_of(g[1:])
                q = (n - D[min(n, 3)]) / tot + left * lower
                fresh[g] = [q, 1.0]
                mass += q
                low += lower
            model[h][1] = max(1e-6, (1 - mass)) / max(1e-6, (1 - low))
        model.update(fresh)
    return vocab, model


class Decoder:
    def __init__(self, vocab, model):
        self.by = collections.defaultdict(list)
        for (l, p), i in vocab.items():
            self.by[l].append((i, p))
        self.m = model

    def lp(self, h, w):
        s = 0.0
        g = h + (w,)
        while True:
            e = self.m.get(g)
            if e:
                return s + math.log(e[0])
            c = self.m.get(g[:-1])
            if c:
                s += math.log(c[1])
            g = g[1:]

    def run(self, w, beam=10):
        st = [dict() for _ in range(len(w) + 1)]
        st[0][(0,)] = (0.0, ())
        for i in range(len(w)):
            for h, (s, out) in sorted(st[i].items(), key=lambda x: -x[1][0])[:beam]:
                for l in (w[i], w[i:i + 2]):
                    if len(l) == 2 or l == w[i]:
                        for g, p in self.by.get(l, ()):
                            if i + len(l) > len(w):
                                continue
                            t = s + self.lp(h, g)
                            nh = (h + (g,))[-(ORDER - 1):]
                            o = st[i + len(l)].get(nh)
                            if o is None or o[0] < t:
                                st[i + len(l)][nh] = (t, out + p)
        best = max(((s + self.lp(h, 1), out) for h, (s, out) in st[len(w)].items()), default=(0, ()))
        return best[1]


def write_dict(words, second, path):
    """u32 count, u32 blocks, u32 offsets[blocks], then blocks of 32: prefix len, suffix len, suffix, phone count, phones"""
    items = sorted(words.items())
    blocks, data = [], bytearray()
    prev = ""
    for i, (w, p) in enumerate(items):
        if i % 32 == 0:
            blocks.append(len(data))
            prev = ""
        k = 0
        while k < min(len(w), len(prev), 255) and w[k] == prev[k]:
            k += 1
        s = w[k:].encode()
        data += bytes([k, len(s)]) + s + bytes([len(p)]) + bytes(p)
        prev = w
    with open(path, "wb") as f:
        f.write(struct.pack("<II", len(items), len(blocks)) + struct.pack("<%dI" % len(blocks), *blocks) + data)


def quant(x):
    """log value -> one byte, steps of 1/14"""
    return max(0, min(255, int(round(-x * 14)) + 60))


def write_lts(vocab, model, path):
    """u32 pairs, then per pair: letters (2 bytes), phones (2 bytes). Then the trie: u32 order, u32 sizes[order], and per
    level arrays of u16 id, u8 log p, u8 backoff, u32 first child (one extra at the end; not for the last level)"""
    out = bytearray(struct.pack("<I", len(vocab)))
    for (l, p), i in sorted(vocab.items(), key=lambda x: x[1]):
        out += bytes([ord(l[0]), ord(l[1]) if len(l) > 1 else 0, p[0] if p else 0, p[1] if len(p) > 1 else 0])
    levels = [sorted(g for g in model if len(g) == k) for k in range(1, ORDER + 1)]
    out += struct.pack("<I", ORDER) + struct.pack("<%dI" % ORDER, *map(len, levels))
    import bisect
    for k, lv in enumerate(levels):
        out += struct.pack("<%dH" % len(lv), *(g[-1] for g in lv))
        out += b"\0" * (-len(out) % 4)
        out += bytes(quant(math.log(model[g][0])) for g in lv)
        if k + 1 < ORDER:
            out += bytes(quant(math.log(model[g][1])) for g in lv)
            out += b"\0" * (-len(out) % 4)
            nx = levels[k + 1]
            out += struct.pack("<%dI" % (len(lv) + 1), *([bisect.bisect_left(nx, g) for g in lv] + [len(nx)]))
        out += b"\0" * (-len(out) % 4)
    with open(path, "wb") as f:
        f.write(out)
    print("  lts:", len(out), "bytes, n-grams", [len(x) for x in levels])


def main():
    words, second = load(sys.argv[1])
    print(len(words), "words")
    if "--eval" in sys.argv:
        r = random.Random(5)
        test = {w: p for w, p in words.items() if r.random() < 0.05}
        train = {w: p for w, p in words.items() if w not in test}
        seqs = align(train)
        for keep in (1, 2, 3):
            d = Decoder(*ngram(seqs, keep))
            ok = ok2 = n = 0
            strip = lambda p: [(x - 1) // 3 if x < 46 else x for x in p]
            for w in list(test)[:2500]:
                p = list(d.run(w))
                n += 1
                alts = [words[w]] + ([second[w]] if w in second else [])
                ok += p in alts
                ok2 += strip(p) in [strip(a) for a in alts]
            print("  keep >=%d: %d n-grams, right %.1f%%, without stress %.1f%%" % (keep, len(d.m), 100 * ok / n, 100 * ok2 / n), flush=True)
        return
    write_dict(words, second, sys.argv[2] + "/en_dict.bin")
    write_lts(*ngram(align(words), 2), sys.argv[2] + "/en_lts.bin")


main()
