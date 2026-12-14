// Reads and rewrites the ONNX file format (protobuf) just as far as GMPiper needs it. Field numbers: onnx.proto3 (Apache 2.0)
#include "pp_onnx.h"

#include <cstring>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

namespace gpp
{
    namespace
    {
        using View = std::string_view;

        // ---- protobuf ----------------------------------------------------------------------------------------------------
        struct Field
        {
            std::uint32_t number = 0;
            std::uint32_t type = 0;
            std::uint64_t value = 0; // varint
            View bytes;              // length-delimited
            View all;                // tag included
        };

        class Parser
        {
        public:
            explicit Parser(View v) : v_(v) {}
            bool ok() const { return ok_; }
            bool next(Field& f)
            {
                if (!ok_ || i_ >= v_.size()) return false;
                const std::size_t start = i_;
                const std::uint64_t tag = varint();
                f.number = static_cast<std::uint32_t>(tag >> 3);
                f.type = static_cast<std::uint32_t>(tag & 7);
                f.value = 0;
                f.bytes = View();
                switch (f.type)
                {
                case 0: f.value = varint(); break;
                case 1: skip(8); break;
                case 2:
                {
                    const std::uint64_t n = varint();
                    if (!ok_ || n > v_.size() - i_) return ok_ = false;
                    f.bytes = v_.substr(i_, static_cast<std::size_t>(n));
                    i_ += static_cast<std::size_t>(n);
                    break;
                }
                case 5: skip(4); break;
                default: ok_ = false;
                }
                if (!ok_ || f.number == 0) return ok_ = false;
                f.all = v_.substr(start, i_ - start);
                return true;
            }

        private:
            std::uint64_t varint()
            {
                std::uint64_t r = 0;
                for (int s = 0; s < 70; s += 7)
                {
                    if (i_ >= v_.size())
                    {
                        ok_ = false;
                        return 0;
                    }
                    const std::uint8_t b = static_cast<std::uint8_t>(v_[i_++]);
                    if (s < 64) r |= static_cast<std::uint64_t>(b & 0x7F) << s;
                    if (!(b & 0x80)) return r;
                }
                ok_ = false;
                return 0;
            }
            void skip(std::size_t n)
            {
                if (n > v_.size() - i_) ok_ = false;
                else i_ += n;
            }
            View v_;
            std::size_t i_ = 0;
            bool ok_ = true;
        };

        void put_varint(std::string& o, std::uint64_t v)
        {
            while (v >= 0x80)
            {
                o.push_back(static_cast<char>(v | 0x80));
                v >>= 7;
            }
            o.push_back(static_cast<char>(v));
        }
        void put_int(std::string& o, std::uint32_t field, std::uint64_t v)
        {
            put_varint(o, field << 3);
            put_varint(o, v);
        }
        void put_bytes(std::string& o, std::uint32_t field, View b)
        {
            put_varint(o, (field << 3) | 2);
            put_varint(o, b.size());
            o.append(b);
        }

        // ---- the parts of a graph ----------------------------------------------------------------------------------------
        struct Node
        {
            View all; // the NodeProto
            View name, op;
            std::vector<View> in, out;
        };

        // Names used inside a node's own sub-graphs (If, Loop) count as its inputs
        void captured(View graph, std::vector<View>& in, int depth)
        {
            if (depth > 8) return;
            Parser p(graph);
            Field f;
            while (p.next(f))
            {
                if (f.number != 1 || f.type != 2) continue;
                Parser n(f.bytes);
                Field g;
                while (n.next(g))
                {
                    if (g.type != 2) continue;
                    if (g.number == 1) in.push_back(g.bytes);
                    else if (g.number == 5)
                    {
                        Parser a(g.bytes);
                        Field h;
                        while (a.next(h))
                            if (h.number == 6 && h.type == 2) captured(h.bytes, in, depth + 1);
                    }
                }
            }
        }

        bool read_node(View v, Node& n)
        {
            n.all = v;
            Parser p(v);
            Field f;
            while (p.next(f))
            {
                if (f.type != 2) continue;
                switch (f.number)
                {
                case 1: n.in.push_back(f.bytes); break;
                case 2: n.out.push_back(f.bytes); break;
                case 3: n.name = f.bytes; break;
                case 4: n.op = f.bytes; break;
                case 5:
                {
                    Parser a(f.bytes);
                    Field g;
                    while (a.next(g))
                        if (g.number == 6 && g.type == 2) captured(g.bytes, n.in, 0);
                    break;
                }
                default: break;
                }
            }
            return p.ok();
        }

        View name_field(View v, std::uint32_t number)
        {
            Parser p(v);
            Field f;
            while (p.next(f))
                if (f.number == number && f.type == 2) return f.bytes;
            return View();
        }

        constexpr std::uint64_t kFloat = 1, kInt64 = 7;

        // ValueInfoProto: a tensor with `rank` free dimensions
        std::string value_info(View name, std::uint64_t type, int rank)
        {
            std::string shape;
            for (int i = 0; i < rank; ++i)
            {
                std::string dim;
                put_bytes(dim, 2, std::string(name) + "_d" + std::to_string(i));
                put_bytes(shape, 1, dim);
            }
            std::string tensor;
            put_int(tensor, 1, type);
            put_bytes(tensor, 2, shape);
            std::string t;
            put_bytes(t, 1, tensor);
            std::string o;
            put_bytes(o, 1, name);
            put_bytes(o, 2, t);
            return o;
        }

        std::string make_node(View op, const std::vector<std::string>& in, const std::vector<std::string>& out, View attributes = View())
        {
            std::string n;
            for (const std::string& s : in) put_bytes(n, 1, s);
            for (const std::string& s : out) put_bytes(n, 2, s);
            put_bytes(n, 3, "gmpiper_" + out[0]);
            put_bytes(n, 4, op);
            n.append(attributes);
            return n;
        }

        // RandomNormalLike(like) -> out becomes: as many values of the input `noise` as `like` has, in its shape
        void seeded_noise(std::vector<std::string>& nodes, const std::string& like, const std::string& out, const std::string& noise)
        {
            const std::string p = noise + "_";
            nodes.push_back(make_node("Shape", {like}, {p + "shape"}));
            // keepdims = 1
            std::string attribute;
            put_bytes(attribute, 1, "keepdims");
            put_int(attribute, 3, 1);
            put_int(attribute, 20, 2); // INT
            std::string wrapped;
            put_bytes(wrapped, 5, attribute);
            nodes.push_back(make_node("ReduceProd", {p + "shape"}, {p + "count"}, wrapped));
            nodes.push_back(make_node("Slice", {noise, "gmpiper_zero", p + "count"}, {p + "flat"}));
            nodes.push_back(make_node("Reshape", {p + "flat", p + "shape"}, {out}));
        }

        std::string zero_initializer()
        {
            std::string t;
            put_int(t, 1, 1); // dims [1]
            put_int(t, 2, kInt64);
            put_bytes(t, 8, "gmpiper_zero");
            put_bytes(t, 9, View("\0\0\0\0\0\0\0\0", 8));
            return t;
        }

        bool starts(View s, View head) { return s.size() >= head.size() && s.compare(0, head.size(), head) == 0; }

        struct Graph
        {
            std::vector<View> model_fields; // everything of the ModelProto but the graph
            std::vector<Node> nodes;
            std::vector<std::pair<View, View>> initializers; // name, TensorProto
            std::vector<std::pair<View, View>> inputs, outputs;
            View name;
        };

        bool parse(View file, Graph& g)
        {
            Parser p(file);
            Field f;
            View graph;
            while (p.next(f))
            {
                if (f.number == 7 && f.type == 2) graph = f.bytes;
                else if (f.number == 1 || f.number == 8) g.model_fields.push_back(f.all); // ir_version, opset_import
            }
            if (!p.ok() || graph.empty()) return false;
            Parser q(graph);
            while (q.next(f))
            {
                if (f.type != 2) continue;
                switch (f.number)
                {
                case 1:
                    g.nodes.emplace_back();
                    if (!read_node(f.bytes, g.nodes.back())) return false;
                    break;
                case 2: g.name = f.bytes; break;
                case 5: g.initializers.emplace_back(name_field(f.bytes, 8), f.bytes); break;
                case 11: g.inputs.emplace_back(name_field(f.bytes, 1), f.bytes); break;
                case 12: g.outputs.emplace_back(name_field(f.bytes, 1), f.bytes); break;
                default: break;
                }
            }
            return q.ok();
        }

        // The nodes that `targets` need, going back until `stops`
        std::vector<char> needed(const Graph& g, const std::vector<View>& targets, const std::unordered_set<View>& stops)
        {
            std::unordered_map<View, std::size_t> maker;
            for (std::size_t i = 0; i < g.nodes.size(); ++i)
                for (View o : g.nodes[i].out) maker.emplace(o, i);
            std::vector<char> keep(g.nodes.size(), 0);
            std::vector<View> todo(targets);
            while (!todo.empty())
            {
                const View t = todo.back();
                todo.pop_back();
                if (stops.count(t)) continue;
                const auto it = maker.find(t);
                if (it == maker.end() || keep[it->second]) continue;
                keep[it->second] = 1;
                for (View i : g.nodes[it->second].in)
                    if (!i.empty()) todo.push_back(i);
            }
            return keep;
        }

        std::string write(const Graph& g, const std::vector<char>& keep, const std::vector<std::string>& noise, const std::vector<std::string>& extra_inputs,
                          bool file_inputs, const std::vector<std::string>& outputs)
        {
            std::unordered_set<View> used;
            std::size_t size = 0;
            for (std::size_t i = 0; i < g.nodes.size(); ++i)
                if (keep[i]) used.insert(g.nodes[i].in.begin(), g.nodes[i].in.end());
            for (const auto& t : g.initializers)
                if (used.count(t.first)) size += t.second.size() + 16;
            std::string graph;
            graph.reserve(size + 4000000);
            std::size_t random = 0;
            bool zero = false;
            for (std::size_t i = 0; i < g.nodes.size(); ++i)
            {
                const Node& n = g.nodes[i];
                const bool is_random = n.op == "RandomNormalLike" && !n.in.empty() && !n.out.empty();
                const std::size_t index = random;
                if (is_random) ++random;
                if (!keep[i]) continue;
                if (is_random && index < noise.size())
                {
                    std::vector<std::string> made;
                    seeded_noise(made, std::string(n.in[0]), std::string(n.out[0]), noise[index]);
                    for (const std::string& m : made) put_bytes(graph, 1, m);
                    zero = true;
                }
                else put_bytes(graph, 1, n.all);
            }
            put_bytes(graph, 2, g.name.empty() ? View("voice") : g.name);
            for (const auto& t : g.initializers)
                if (used.count(t.first)) put_bytes(graph, 5, t.second);
            if (zero) put_bytes(graph, 5, zero_initializer());
            if (file_inputs)
                for (const auto& t : g.inputs) put_bytes(graph, 11, t.second);
            if (zero)
                for (const std::string& s : noise) put_bytes(graph, 11, value_info(s, kFloat, 1));
            for (const std::string& s : extra_inputs) put_bytes(graph, 11, s);
            for (const std::string& s : outputs) put_bytes(graph, 12, s);

            std::string model;
            model.reserve(graph.size() + 256);
            for (View f : g.model_fields) model.append(f);
            put_bytes(model, 2, "gmpiper");
            put_bytes(model, 7, graph);
            return model;
        }
    }

    VoiceGraphs prepare_voice(const std::uint8_t* data, std::size_t size)
    {
        VoiceGraphs v;
        Graph g;
        if (!parse(View(reinterpret_cast<const char*>(data), size), g) || g.outputs.empty())
        {
            v.error = "not an ONNX file, or a damaged one";
            return v;
        }
        bool input = false, lengths = false, scales = false;
        for (const auto& i : g.inputs)
        {
            input = input || i.first == "input";
            lengths = lengths || i.first == "input_lengths";
            scales = scales || i.first == "scales";
            v.has_sid = v.has_sid || i.first == "sid";
        }
        if (!input || !lengths || !scales)
        {
            v.error = "an ONNX model, but not a Piper voice (it has no input, input_lengths and scales)";
            return v;
        }
        const View audio = g.outputs[0].first;
        v.audio = std::string(audio);

        // The phoneme lengths: the only rounding up in the graph
        int ceils = 0;
        View durations;
        std::size_t randoms = 0;
        for (const Node& n : g.nodes)
        {
            if (n.op == "Ceil" && !n.out.empty())
            {
                ++ceils;
                durations = n.out[0];
            }
            if (n.op == "RandomNormalLike") v.noise.push_back("gmpiper_noise_" + std::to_string(randoms++));
        }
        if (ceils == 1) v.durations = std::string(durations);

        // The decoder: the nodes named /dec/... and what follows them. What they take from the rest is z and the speaker
        std::unordered_set<View> inside, constants;
        for (const auto& t : g.initializers) constants.insert(t.first);
        std::unordered_map<View, const Node*> maker;
        for (const Node& n : g.nodes)
            for (View o : n.out) maker.emplace(o, &n);
        View z, speaker;
        bool good = !v.durations.empty();
        for (const Node& n : g.nodes)
        {
            if (!starts(n.name, "/dec/")) continue;
            for (View i : n.in)
            {
                if (i.empty() || constants.count(i)) continue;
                const auto m = maker.find(i);
                if (m == maker.end() || starts(m->second->name, "/dec/") || m->second->op == "Constant") continue;
                if (n.name == "/dec/conv_pre/Conv" && (z.empty() || z == i)) z = i;
                else if (n.name == "/dec/cond/Conv" && (speaker.empty() || speaker == i)) speaker = i;
                else good = false;
            }
        }
        if (good && !z.empty())
        {
            std::unordered_set<View> stops = {z};
            if (!speaker.empty()) stops.insert(speaker);
            const std::vector<char> decoder = needed(g, {audio}, stops);
            // it must not depend on anything else
            for (std::size_t i = 0; i < g.nodes.size() && good; ++i)
            {
                if (!decoder[i]) continue;
                if (g.nodes[i].op == "RandomNormalLike") good = false;
                for (View in : g.nodes[i].in)
                    for (const auto& t : g.inputs) good = good && in != t.first;
            }
            if (good)
            {
                std::vector<View> targets = {z, durations};
                std::vector<std::string> out = {value_info(z, kFloat, 3), value_info(durations, kFloat, 3)}, in = {value_info(z, kFloat, 3)};
                if (!speaker.empty())
                {
                    targets.push_back(speaker);
                    out.push_back(value_info(speaker, kFloat, 3));
                    in.push_back(value_info(speaker, kFloat, 3));
                }
                v.encoder = write(g, needed(g, targets, {}), v.noise, {}, true, out);
                v.decoder = write(g, decoder, {}, in, false, {std::string(g.outputs[0].second)});
                v.z = std::string(z);
                v.speaker = std::string(speaker);
                v.split = true;
                return v;
            }
        }
        std::vector<View> targets = {audio};
        std::vector<std::string> out = {std::string(g.outputs[0].second)};
        if (!v.durations.empty())
        {
            targets.push_back(durations);
            out.push_back(value_info(durations, kFloat, 3));
        }
        v.encoder = write(g, needed(g, targets, {}), v.noise, {}, true, out);
        return v;
    }
}
