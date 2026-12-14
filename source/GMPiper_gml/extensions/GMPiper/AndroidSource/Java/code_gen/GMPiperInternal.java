package ${YYAndroidPackageName};
import static com.gamemaker.ExtensionCore.ExtBridge.GMPiperBridge.*;
import java.lang.String;
import java.nio.ByteBuffer;

public class GMPiperInternal extends RunnerSocial {
    public double __EXT_NATIVE__GMPiper_invocation_handler(ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__GMPiper_invocation_handler(__ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__GMPiper_queue_buffer(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__GMPiper_queue_buffer(__arg_buffer, __arg_buffer_length);
    }
    public String __EXT_NATIVE__piper_get_version()
    {
        return __EXT_JNI__piper_get_version();
    }
    public String __EXT_NATIVE__piper_get_runtime_version()
    {
        return __EXT_JNI__piper_get_runtime_version();
    }
    public double __EXT_NATIVE__piper_get_availability()
    {
        return __EXT_JNI__piper_get_availability();
    }
    public double __EXT_NATIVE__piper_shutdown()
    {
        return __EXT_JNI__piper_shutdown();
    }
    public String __EXT_NATIVE__piper_last_error()
    {
        return __EXT_JNI__piper_last_error();
    }
    public double __EXT_NATIVE__piper_voice_load(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__piper_voice_load(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE__piper_voice_load_buffer(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__piper_voice_load_buffer(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE__piper_voice_free(double voice)
    {
        return __EXT_JNI__piper_voice_free(voice);
    }
    public double __EXT_NATIVE__piper_voice_is_ready(double voice)
    {
        return __EXT_JNI__piper_voice_is_ready(voice);
    }
    public double __EXT_NATIVE__piper_voice_get_info(double voice, ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__piper_voice_get_info(voice, __ret_buffer, __ret_buffer_length);
    }
    public String __EXT_NATIVE__piper_voice_get_speaker_name(double voice, double speaker)
    {
        return __EXT_JNI__piper_voice_get_speaker_name(voice, speaker);
    }
    public double __EXT_NATIVE__piper_voice_find_speaker(double voice, String speaker_name)
    {
        return __EXT_JNI__piper_voice_find_speaker(voice, speaker_name);
    }
    public double __EXT_NATIVE__piper_speak(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__piper_speak(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE__piper_utterance_cancel(double utterance)
    {
        return __EXT_JNI__piper_utterance_cancel(utterance);
    }
    public double __EXT_NATIVE__piper_cancel_all()
    {
        return __EXT_JNI__piper_cancel_all();
    }
    public double __EXT_NATIVE__piper_utterance_free(double utterance)
    {
        return __EXT_JNI__piper_utterance_free(utterance);
    }
    public double __EXT_NATIVE__piper_utterance_is_valid(double utterance)
    {
        return __EXT_JNI__piper_utterance_is_valid(utterance);
    }
    public double __EXT_NATIVE__piper_utterance_get_info(double utterance, ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__piper_utterance_get_info(utterance, __ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__piper_utterance_read(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        return __EXT_JNI__piper_utterance_read(__arg_buffer, __arg_buffer_length);
    }
    public double __EXT_NATIVE__piper_utterance_save_wav(double utterance, String path)
    {
        return __EXT_JNI__piper_utterance_save_wav(utterance, path);
    }
    public double __EXT_NATIVE__piper_utterance_get_phoneme(double utterance, double index, ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__piper_utterance_get_phoneme(utterance, index, __ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__piper_utterance_get_word(double utterance, double index, ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__piper_utterance_get_word(utterance, index, __ret_buffer, __ret_buffer_length);
    }
    public double __EXT_NATIVE__piper_utterance_get_mouth(double utterance, double seconds, ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __EXT_JNI__piper_utterance_get_mouth(utterance, seconds, __ret_buffer, __ret_buffer_length);
    }
    public String __EXT_NATIVE__piper_phonemize(String text, double accent)
    {
        return __EXT_JNI__piper_phonemize(text, accent);
    }
    public double __EXT_NATIVE__piper_dictionary_set(String word, String phonemes)
    {
        return __EXT_JNI__piper_dictionary_set(word, phonemes);
    }
    public double __EXT_NATIVE__piper_dictionary_clear()
    {
        return __EXT_JNI__piper_dictionary_clear();
    }
}