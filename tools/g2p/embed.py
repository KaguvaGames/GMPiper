"""en_dict.bin + en_lts.bin -> pp_en_data.cpp (C++ arrays of 64-bit words, little endian: every target is)

    python3 tools/g2p/embed.py en_dict.bin en_lts.bin pp_en_data.cpp"""
import struct, sys

with open(sys.argv[3], "w", newline="\n") as f:
    f.write("// Made by tools/g2p/embed.py from CMUdict (its licence is in LICENSING.md). Do not edit.\n"
            '#include "pp_en_data.h"\n\nnamespace gpp\n{\n')
    for path, name in ((sys.argv[1], "kEnglishDict"), (sys.argv[2], "kEnglishLts")):
        d = open(path, "rb").read()
        d += b"\0" * (-len(d) % 8)
        v = struct.unpack("<%dQ" % (len(d) // 8), d)
        f.write("    extern const std::uint64_t %s[%d] = {\n" % (name, len(v)))
        for i in range(0, len(v), 8):
            f.write(",".join("0x%x" % x for x in v[i:i + 8]) + ",\n")
        f.write("    };\n")
    f.write("}\n")
