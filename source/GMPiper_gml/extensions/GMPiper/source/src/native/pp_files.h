// GMPiper: reading the game's files on every platform
#pragma once

#include <string>

namespace gpp::files
{
    // A path as GML gives it: an included file ("piper/voice.onnx"), or a full path (game_save_id + ...)
    bool read(const std::string& path, std::string& out);
    bool write(const std::string& path, const std::string& data);
}
