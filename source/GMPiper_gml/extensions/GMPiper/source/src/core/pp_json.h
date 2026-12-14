// GMPiper: a small JSON reader for the voices' .onnx.json files
#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace gpp
{
    struct Json
    {
        enum class Type { Null, Bool, Number, String, Array, Object };
        Type type = Type::Null;
        bool flag = false;
        double number = 0;
        std::string text; // UTF-8
        std::vector<Json> items;
        std::vector<std::pair<std::string, Json>> members; // in file order

        const Json* find(std::string_view name) const;                  // nullptr: not an object, or no such member
        double number_or(std::string_view name, double other) const;
        std::string string_or(std::string_view name, const char* other) const;
    };

    // false: not JSON
    bool parse_json(std::string_view text, Json& out);
}
