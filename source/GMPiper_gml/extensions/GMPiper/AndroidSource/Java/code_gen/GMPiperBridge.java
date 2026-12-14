package com.gamemaker.ExtensionCore.ExtBridge;
import java.lang.String;
import java.nio.ByteBuffer;
import ${YYAndroidPackageName}.GMExtUtils;

public final class GMPiperBridge {
    static {
        // this is the extension lib name
        System.loadLibrary("GMPiper");
        nativeRegister();
    }
    // this registers the native functions on the C++ layer
    private static native void nativeRegister();

    public static String __EXT_JAVA__GetExtensionOption(String extName, String optName)
    {
        return GMExtUtils.GetExtensionOption(extName, optName);
    }

    public static native double __EXT_JNI__GMPiper_invocation_handler(ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__GMPiper_queue_buffer(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native String __EXT_JNI__piper_get_version();
    public static native String __EXT_JNI__piper_get_runtime_version();
    public static native double __EXT_JNI__piper_get_availability();
    public static native double __EXT_JNI__piper_shutdown();
    public static native String __EXT_JNI__piper_last_error();
    public static native double __EXT_JNI__piper_voice_load(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI__piper_voice_load_buffer(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI__piper_voice_free(double voice);
    public static native double __EXT_JNI__piper_voice_is_ready(double voice);
    public static native double __EXT_JNI__piper_voice_get_info(double voice, ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native String __EXT_JNI__piper_voice_get_speaker_name(double voice, double speaker);
    public static native double __EXT_JNI__piper_voice_find_speaker(double voice, String speaker_name);
    public static native double __EXT_JNI__piper_speak(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI__piper_utterance_cancel(double utterance);
    public static native double __EXT_JNI__piper_cancel_all();
    public static native double __EXT_JNI__piper_utterance_free(double utterance);
    public static native double __EXT_JNI__piper_utterance_is_valid(double utterance);
    public static native double __EXT_JNI__piper_utterance_get_info(double utterance, ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__piper_utterance_read(ByteBuffer __arg_buffer, double __arg_buffer_length);
    public static native double __EXT_JNI__piper_utterance_save_wav(double utterance, String path);
    public static native double __EXT_JNI__piper_utterance_get_phoneme(double utterance, double index, ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__piper_utterance_get_word(double utterance, double index, ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native double __EXT_JNI__piper_utterance_get_mouth(double utterance, double seconds, ByteBuffer __ret_buffer, double __ret_buffer_length);
    public static native String __EXT_JNI__piper_phonemize(String text, double accent);
    public static native double __EXT_JNI__piper_dictionary_set(String word, String phonemes);
    public static native double __EXT_JNI__piper_dictionary_clear();
}