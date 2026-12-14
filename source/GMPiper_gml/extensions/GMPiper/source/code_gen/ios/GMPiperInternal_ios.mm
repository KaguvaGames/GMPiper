// ##### extgen :: Auto-generated file do not edit!! #####

#import "GMPiperInternal_ios.h"
#import "native/GMPiperInternal_exports.h"
#import <objc/runtime.h>


extern "C" const char* extOptGetString(char* _ext, char* _opt);

// Adapter: matches const signature expected by the C++ API
static const char* ExtOptGetString(const char* ext, const char* opt)
{
    return extOptGetString(const_cast<char*>(ext), const_cast<char*>(opt));
}

static BOOL GMIsSubclassOf(Class cls, Class base)
{
    for (Class c = cls; c != Nil; c = class_getSuperclass(c)) {
        if (c == base) return YES;
    }
    return NO;
}

static void GMInjectSelectorsIntoSubclass(Class subclass, Class base)
{
    // Build set of methods already defined on subclass
    unsigned subCount = 0;
    Method *subList = class_copyMethodList(subclass, &subCount);

    CFMutableSetRef owned = CFSetCreateMutable(kCFAllocatorDefault, 0, NULL);
    for (unsigned i = 0; i < subCount; ++i) {
        CFSetAddValue(owned, method_getName(subList[i]));
    }

    // Walk base class methods
    unsigned baseCount = 0;
    Method *baseList = class_copyMethodList(base, &baseCount);

    for (unsigned i = 0; i < baseCount; ++i) {
        SEL sel = method_getName(baseList[i]);
        const char *name = sel_getName(sel);

        // Only inject extension selectors (methods prefixed with __EXT_NATIVE__)
        if (!name || strncmp(name, "__EXT_NATIVE__", 13) != 0) continue;

        // Add only if subclass doesn't already have it
        if (!CFSetContainsValue(owned, sel)) {
            IMP imp = method_getImplementation(baseList[i]);
            const char *types = method_getTypeEncoding(baseList[i]);
            if (class_addMethod(subclass, sel, imp, types)) {
                CFSetAddValue(owned, sel);
            }
        }
    }

    if (subList) free(subList);
    if (baseList) free(baseList);
    if (owned) CFRelease(owned);
}

@implementation GMPiperInternal

+ (void)load
{
    // Find all loaded classes
    int num = objc_getClassList(NULL, 0);
    if (num <= 0) return;

    Class *classes = (Class *)malloc(sizeof(Class) * (unsigned)num);
    num = objc_getClassList(classes, num);

    Class base = [GMPiperInternal class];

    for (int i = 0; i < num; ++i) {
        Class cls = classes[i];
        if (cls == base) continue;

        // We only care about direct or indirect subclasses
        if (GMIsSubclassOf(cls, base)) {
            GMInjectSelectorsIntoSubclass(cls, base);
        }
    }

    free(classes);

    gm::details::GMRTRunnerInterface ri{};
    ri.ExtOptGetString = &ExtOptGetString;
    GMExtensionInitialise(&ri, sizeof(ri));
}

- (char*)__EXT_NATIVE__piper_get_version
{
    return __EXT_NATIVE__piper_get_version();
}
- (char*)__EXT_NATIVE__piper_get_runtime_version
{
    return __EXT_NATIVE__piper_get_runtime_version();
}
- (double)__EXT_NATIVE__piper_get_availability
{
    return __EXT_NATIVE__piper_get_availability();
}
- (double)__EXT_NATIVE__piper_shutdown
{
    return __EXT_NATIVE__piper_shutdown();
}
- (char*)__EXT_NATIVE__piper_last_error
{
    return __EXT_NATIVE__piper_last_error();
}
- (double)__EXT_NATIVE__piper_voice_load:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__piper_voice_load(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__piper_voice_load_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__piper_voice_load_buffer(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__piper_voice_free:(double)voice
{
    return __EXT_NATIVE__piper_voice_free(voice);
}
- (double)__EXT_NATIVE__piper_voice_is_ready:(double)voice
{
    return __EXT_NATIVE__piper_voice_is_ready(voice);
}
- (double)__EXT_NATIVE__piper_voice_get_info:(double)voice arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length
{
    return __EXT_NATIVE__piper_voice_get_info(voice, __ret_buffer, __ret_buffer_length);
}
- (char*)__EXT_NATIVE__piper_voice_get_speaker_name:(double)voice arg1:(double)speaker
{
    return __EXT_NATIVE__piper_voice_get_speaker_name(voice, speaker);
}
- (double)__EXT_NATIVE__piper_voice_find_speaker:(double)voice arg1:(char*)speaker_name
{
    return __EXT_NATIVE__piper_voice_find_speaker(voice, speaker_name);
}
- (double)__EXT_NATIVE__piper_speak:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__piper_speak(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__piper_utterance_cancel:(double)utterance
{
    return __EXT_NATIVE__piper_utterance_cancel(utterance);
}
- (double)__EXT_NATIVE__piper_cancel_all
{
    return __EXT_NATIVE__piper_cancel_all();
}
- (double)__EXT_NATIVE__piper_utterance_free:(double)utterance
{
    return __EXT_NATIVE__piper_utterance_free(utterance);
}
- (double)__EXT_NATIVE__piper_utterance_is_valid:(double)utterance
{
    return __EXT_NATIVE__piper_utterance_is_valid(utterance);
}
- (double)__EXT_NATIVE__piper_utterance_get_info:(double)utterance arg1:(char*)__ret_buffer arg2:(double)__ret_buffer_length
{
    return __EXT_NATIVE__piper_utterance_get_info(utterance, __ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__piper_utterance_read:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__piper_utterance_read(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__piper_utterance_save_wav:(double)utterance arg1:(char*)path
{
    return __EXT_NATIVE__piper_utterance_save_wav(utterance, path);
}
- (double)__EXT_NATIVE__piper_utterance_get_phoneme:(double)utterance arg1:(double)index arg2:(char*)__ret_buffer arg3:(double)__ret_buffer_length
{
    return __EXT_NATIVE__piper_utterance_get_phoneme(utterance, index, __ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__piper_utterance_get_word:(double)utterance arg1:(double)index arg2:(char*)__ret_buffer arg3:(double)__ret_buffer_length
{
    return __EXT_NATIVE__piper_utterance_get_word(utterance, index, __ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__piper_utterance_get_mouth:(double)utterance arg1:(double)seconds arg2:(char*)__ret_buffer arg3:(double)__ret_buffer_length
{
    return __EXT_NATIVE__piper_utterance_get_mouth(utterance, seconds, __ret_buffer, __ret_buffer_length);
}
- (char*)__EXT_NATIVE__piper_phonemize:(char*)text arg1:(double)accent
{
    return __EXT_NATIVE__piper_phonemize(text, accent);
}
- (double)__EXT_NATIVE__piper_dictionary_set:(char*)word arg1:(char*)phonemes
{
    return __EXT_NATIVE__piper_dictionary_set(word, phonemes);
}
- (double)__EXT_NATIVE__piper_dictionary_clear
{
    return __EXT_NATIVE__piper_dictionary_clear();
}
- (double)__EXT_NATIVE__GMPiper_invocation_handler:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__GMPiper_invocation_handler(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__GMPiper_queue_buffer:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__GMPiper_queue_buffer(__arg_buffer, __arg_buffer_length);
}
@end

