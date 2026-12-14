// ##### extgen :: Auto-generated file do not edit!! #####

#include "GMPiperInternal_native.h"
#include "GMPiperInternal_exports.h"

using namespace gm_structs;
using namespace gm::wire::codec;

static gm::runtime::DispatchQueue __dispatch_queue;

// Internal function used for fetching dispatched function calls to GML
GMEXPORT double __EXT_NATIVE__GMPiper_invocation_handler(char* __ret_buffer, double __ret_buffer_length)
{
    gm::byteio::BufferWriter __bw{ __ret_buffer, static_cast<size_t>(__ret_buffer_length) };
    return __dispatch_queue.fetch(__bw);
}

static std::queue<gm::wire::GMBuffer> __buffer_queue;

// Internal function used for queueing buffers to native code
GMEXPORT double __EXT_NATIVE__GMPiper_queue_buffer(char* __arg_buffer, double __arg_buffer_length)
{
    gm::wire::GMBuffer __buff{__arg_buffer, static_cast<uint64_t>(__arg_buffer_length)};
    __buffer_queue.push(__buff);

    return 1.0;
}

GMEXPORT char* __EXT_NATIVE__piper_get_version()
{
    static std::string __result;
    __result = piper_get_version();
    return (char*)__result.c_str();
}

GMEXPORT char* __EXT_NATIVE__piper_get_runtime_version()
{
    static std::string __result;
    __result = piper_get_runtime_version();
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__piper_get_availability()
{
    auto&& __result = piper_get_availability();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__piper_shutdown()
{
    auto&& __result = piper_shutdown();
    return static_cast<double>(__result);
}

GMEXPORT char* __EXT_NATIVE__piper_last_error()
{
    static std::string __result;
    __result = piper_last_error();
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__piper_voice_load(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: model_path, type: String
    std::string_view model_path = gm::wire::codec::readValue<std::string_view>(__br);

    // field: options, type: optional<struct PiperVoiceOptions>
    std::optional<gm_structs::PiperVoiceOptions> options = gm::wire::codec::readOptional<gm_structs::PiperVoiceOptions>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = piper_voice_load(model_path, options, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__piper_voice_load_buffer(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: model, type: Buffer
    gm::wire::GMBuffer model = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Int32
    std::int32_t offset = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: size, type: Int32
    std::int32_t size = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: config_json, type: String
    std::string_view config_json = gm::wire::codec::readValue<std::string_view>(__br);

    // field: options, type: optional<struct PiperVoiceOptions>
    std::optional<gm_structs::PiperVoiceOptions> options = gm::wire::codec::readOptional<gm_structs::PiperVoiceOptions>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = piper_voice_load_buffer(model, offset, size, config_json, options, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__piper_voice_free(double voice)
{
    auto&& __result = piper_voice_free(static_cast<std::int32_t>(voice));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__piper_voice_is_ready(double voice)
{
    auto&& __result = piper_voice_is_ready(static_cast<std::int32_t>(voice));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__piper_voice_get_info(double voice, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = piper_voice_get_info(static_cast<std::int32_t>(voice));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: struct PiperVoiceInfo
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT char* __EXT_NATIVE__piper_voice_get_speaker_name(double voice, double speaker)
{
    static std::string __result;
    __result = piper_voice_get_speaker_name(static_cast<std::int32_t>(voice), static_cast<std::int32_t>(speaker));
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__piper_voice_find_speaker(double voice, char* speaker_name)
{
    auto&& __result = piper_voice_find_speaker(static_cast<std::int32_t>(voice), speaker_name);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__piper_speak(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: voice, type: Int32
    std::int32_t voice = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: text, type: String
    std::string_view text = gm::wire::codec::readValue<std::string_view>(__br);

    // field: options, type: optional<struct PiperSpeakOptions>
    std::optional<gm_structs::PiperSpeakOptions> options = gm::wire::codec::readOptional<gm_structs::PiperSpeakOptions>(__br);

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = piper_speak(voice, text, options, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__piper_utterance_cancel(double utterance)
{
    auto&& __result = piper_utterance_cancel(static_cast<std::int32_t>(utterance));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__piper_cancel_all()
{
    auto&& __result = piper_cancel_all();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__piper_utterance_free(double utterance)
{
    auto&& __result = piper_utterance_free(static_cast<std::int32_t>(utterance));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__piper_utterance_is_valid(double utterance)
{
    auto&& __result = piper_utterance_is_valid(static_cast<std::int32_t>(utterance));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__piper_utterance_get_info(double utterance, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = piper_utterance_get_info(static_cast<std::int32_t>(utterance));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: struct PiperUtteranceInfo
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__piper_utterance_read(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: utterance, type: Int32
    std::int32_t utterance = gm::wire::codec::readValue<std::int32_t>(__br);

    // field: first_sample, type: Float64
    double first_sample = gm::wire::codec::readValue<double>(__br);

    // field: sample_count, type: Float64
    double sample_count = gm::wire::codec::readValue<double>(__br);

    // field: buffer, type: Buffer
    gm::wire::GMBuffer buffer = __buffer_queue.front();
    __buffer_queue.pop();

    // field: offset, type: Int32
    std::int32_t offset = gm::wire::codec::readValue<std::int32_t>(__br);

    auto&& __result = piper_utterance_read(utterance, first_sample, sample_count, buffer, offset);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__piper_utterance_save_wav(double utterance, char* path)
{
    auto&& __result = piper_utterance_save_wav(static_cast<std::int32_t>(utterance), path);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__piper_utterance_get_phoneme(double utterance, double index, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = piper_utterance_get_phoneme(static_cast<std::int32_t>(utterance), static_cast<std::int32_t>(index));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: struct PiperPhoneme
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__piper_utterance_get_word(double utterance, double index, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = piper_utterance_get_word(static_cast<std::int32_t>(utterance), static_cast<std::int32_t>(index));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: struct PiperWord
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__piper_utterance_get_mouth(double utterance, double seconds, char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = piper_utterance_get_mouth(static_cast<std::int32_t>(utterance), static_cast<double>(seconds));
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: struct PiperMouth
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT char* __EXT_NATIVE__piper_phonemize(char* text, double accent)
{
    static std::string __result;
    __result = piper_phonemize(text, static_cast<std::int32_t>(accent));
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__piper_dictionary_set(char* word, char* phonemes)
{
    auto&& __result = piper_dictionary_set(word, phonemes);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__piper_dictionary_clear()
{
    auto&& __result = piper_dictionary_clear();
    return static_cast<double>(__result);
}

