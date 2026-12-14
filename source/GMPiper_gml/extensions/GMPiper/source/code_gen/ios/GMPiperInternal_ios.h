// ##### extgen :: Auto-generated file do not edit!! #####

#import <Foundation/Foundation.h>

@interface GMPiperInternal : NSObject
- (char*)__EXT_NATIVE__piper_get_version;
- (char*)__EXT_NATIVE__piper_get_runtime_version;
- (double)__EXT_NATIVE__piper_get_availability;
- (double)__EXT_NATIVE__piper_shutdown;
- (char*)__EXT_NATIVE__piper_last_error;
- (double)__EXT_NATIVE__piper_voice_load:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__piper_voice_load_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__piper_voice_free:(double)voice;
- (double)__EXT_NATIVE__piper_voice_is_ready:(double)voice;
- (double)__EXT_NATIVE__piper_voice_get_info:(double)voice arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length;
- (char*)__EXT_NATIVE__piper_voice_get_speaker_name:(double)voice arg1:(double)speaker;
- (double)__EXT_NATIVE__piper_voice_find_speaker:(double)voice arg1:(char*)speaker_name;
- (double)__EXT_NATIVE__piper_speak:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__piper_utterance_cancel:(double)utterance;
- (double)__EXT_NATIVE__piper_cancel_all;
- (double)__EXT_NATIVE__piper_utterance_free:(double)utterance;
- (double)__EXT_NATIVE__piper_utterance_is_valid:(double)utterance;
- (double)__EXT_NATIVE__piper_utterance_get_info:(double)utterance arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__piper_utterance_read:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__piper_utterance_save_wav:(double)utterance arg1:(char*)path;
- (double)__EXT_NATIVE__piper_utterance_get_phoneme:(double)utterance arg1:(double)index arg2:(char*)__ret_buffer arg3:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__piper_utterance_get_word:(double)utterance arg1:(double)index arg2:(char*)__ret_buffer arg3:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__piper_utterance_get_mouth:(double)utterance arg1:(double)seconds arg2:(char*)__ret_buffer arg3:(double)__ret_buffer_length;
- (char*)__EXT_NATIVE__piper_phonemize:(char*)text arg1:(double)accent;
- (double)__EXT_NATIVE__piper_dictionary_set:(char*)word arg1:(char*)phonemes;
- (double)__EXT_NATIVE__piper_dictionary_clear;
- (double)__EXT_NATIVE__GMPiper_invocation_handler:(char*)__ret_buffer arg1:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__GMPiper_queue_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
@end

