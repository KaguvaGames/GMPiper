// ##### extgen :: Auto-generated file do not edit!! #####

#pragma once
#include "core/GMExtUtils.h"

// Internal function used for fetching dispatched function calls to GML
GMEXPORT double __EXT_NATIVE__GMPiper_invocation_handler(char* __ret_buffer, double __ret_buffer_length);

// Internal function used for queueing buffers to native code
GMEXPORT double __EXT_NATIVE__GMPiper_queue_buffer(char* __arg_buffer, double __arg_buffer_length);

GMEXPORT char* __EXT_NATIVE__piper_get_version();
GMEXPORT char* __EXT_NATIVE__piper_get_runtime_version();
GMEXPORT double __EXT_NATIVE__piper_get_availability();
GMEXPORT double __EXT_NATIVE__piper_shutdown();
GMEXPORT char* __EXT_NATIVE__piper_last_error();
GMEXPORT double __EXT_NATIVE__piper_voice_load(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__piper_voice_load_buffer(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__piper_voice_free(double voice);
GMEXPORT double __EXT_NATIVE__piper_voice_is_ready(double voice);
GMEXPORT double __EXT_NATIVE__piper_voice_get_info(double voice, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT char* __EXT_NATIVE__piper_voice_get_speaker_name(double voice, double speaker);
GMEXPORT double __EXT_NATIVE__piper_voice_find_speaker(double voice, char* speaker_name);
GMEXPORT double __EXT_NATIVE__piper_speak(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__piper_utterance_cancel(double utterance);
GMEXPORT double __EXT_NATIVE__piper_cancel_all();
GMEXPORT double __EXT_NATIVE__piper_utterance_free(double utterance);
GMEXPORT double __EXT_NATIVE__piper_utterance_is_valid(double utterance);
GMEXPORT double __EXT_NATIVE__piper_utterance_get_info(double utterance, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__piper_utterance_read(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__piper_utterance_save_wav(double utterance, char* path);
GMEXPORT double __EXT_NATIVE__piper_utterance_get_phoneme(double utterance, double index, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__piper_utterance_get_word(double utterance, double index, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__piper_utterance_get_mouth(double utterance, double seconds, char* __ret_buffer, double __ret_buffer_length);
GMEXPORT char* __EXT_NATIVE__piper_phonemize(char* text, double accent);
GMEXPORT double __EXT_NATIVE__piper_dictionary_set(char* word, char* phonemes);
GMEXPORT double __EXT_NATIVE__piper_dictionary_clear();

