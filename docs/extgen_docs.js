/**
 * @function_partial piper_get_version
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial piper_get_runtime_version
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial piper_get_availability
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial piper_shutdown
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial piper_last_error
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial piper_voice_load
 * @param {String} model_path
 * @param {Struct.PiperVoiceOptions} [options]
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial piper_voice_load_buffer
 * @param {Buffer} model
 * @param {Real} offset
 * @param {Real} size
 * @param {String} config_json
 * @param {Struct.PiperVoiceOptions} [options]
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial piper_voice_free
 * @param {Real} voice
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial piper_voice_is_ready
 * @param {Real} voice
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial piper_voice_get_info
 * @param {Real} voice
 * @returns {Struct.PiperVoiceInfo}
 * @function_end
 */

/**
 * @function_partial piper_voice_get_speaker_name
 * @param {Real} voice
 * @param {Real} speaker
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial piper_voice_find_speaker
 * @param {Real} voice
 * @param {String} speaker_name
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial piper_speak
 * @param {Real} voice
 * @param {String} text
 * @param {Struct.PiperSpeakOptions} [options]
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial piper_utterance_cancel
 * @param {Real} utterance
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial piper_cancel_all
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial piper_utterance_free
 * @param {Real} utterance
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial piper_utterance_is_valid
 * @param {Real} utterance
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial piper_utterance_get_info
 * @param {Real} utterance
 * @returns {Struct.PiperUtteranceInfo}
 * @function_end
 */

/**
 * @function_partial piper_utterance_read
 * @param {Real} utterance
 * @param {Real} first_sample
 * @param {Real} sample_count
 * @param {Buffer} buffer
 * @param {Real} offset
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial piper_utterance_save_wav
 * @param {Real} utterance
 * @param {String} path
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial piper_utterance_get_phoneme
 * @param {Real} utterance
 * @param {Real} index
 * @returns {Struct.PiperPhoneme}
 * @function_end
 */

/**
 * @function_partial piper_utterance_get_word
 * @param {Real} utterance
 * @param {Real} index
 * @returns {Struct.PiperWord}
 * @function_end
 */

/**
 * @function_partial piper_utterance_get_mouth
 * @param {Real} utterance
 * @param {Real} seconds
 * @returns {Struct.PiperMouth}
 * @function_end
 */

/**
 * @function_partial piper_phonemize
 * @param {String} text
 * @param {Real} accent
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial piper_dictionary_set
 * @param {String} word
 * @param {String} phonemes
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial piper_dictionary_clear
 * @returns {Real}
 * @function_end
 */

/**
 * @struct_partial PiperVoiceOptions
 * @member {String} [config_path]
 * @member {Real} [threads]
 * @member {Real} [accent]
 * @struct_end
 */

/**
 * @struct_partial PiperSpeakOptions
 * @member {Real} [speaker]
 * @member {Real} [speed]
 * @member {Real} [expressiveness]
 * @member {Real} [rhythm]
 * @member {Real} [volume]
 * @member {Real} [sentence_pause]
 * @member {Real} [seed]
 * @member {Bool} [phonemes]
 * @struct_end
 */

/**
 * @struct_partial PiperVoiceInfo
 * @member {Real} voice
 * @member {Bool} ready
 * @member {Real} status
 * @member {String} error_message
 * @member {String} language
 * @member {Real} accent
 * @member {String} quality
 * @member {Real} sample_rate
 * @member {Real} speaker_count
 * @member {Bool} streams
 * @member {Bool} has_timings
 * @member {Real} load_ms
 * @struct_end
 */

/**
 * @struct_partial PiperEvent
 * @member {Real} event
 * @member {Real} utterance
 * @member {Real} voice
 * @member {Real} status
 * @member {String} error_message
 * @member {Real} first_sample
 * @member {Real} sample_count
 * @member {Real} total_samples
 * @member {Real} sample_rate
 * @struct_end
 */

/**
 * @struct_partial PiperUtteranceInfo
 * @member {Real} utterance
 * @member {Real} voice
 * @member {Real} state
 * @member {Real} status
 * @member {String} error_message
 * @member {Real} sample_count
 * @member {Real} sample_rate
 * @member {Real} seconds
 * @member {Real} phoneme_count
 * @member {Real} word_count
 * @member {Real} sentence_count
 * @member {Real} sentences_done
 * @member {Real} seed
 * @member {Real} first_audio_ms
 * @member {Real} total_ms
 * @struct_end
 */

/**
 * @struct_partial PiperPhoneme
 * @member {Bool} found
 * @member {String} symbol
 * @member {Real} start_time
 * @member {Real} end_time
 * @member {Real} word
 * @member {Real} viseme
 * @struct_end
 */

/**
 * @struct_partial PiperWord
 * @member {Bool} found
 * @member {String} word_text
 * @member {Real} text_position
 * @member {Real} text_length
 * @member {Bool} spoken
 * @member {Real} start_time
 * @member {Real} end_time
 * @struct_end
 */

/**
 * @struct_partial PiperMouth
 * @member {Real} viseme
 * @member {Real} open
 * @member {Real} wide
 * @member {Real} round
 * @member {Real} loudness
 * @member {Real} phoneme
 * @member {Real} word
 * @struct_end
 */

/**
 * @enum_partial PiperStatus
 * @member Ok
 * @member InvalidHandle
 * @member InvalidArgument
 * @member FileNotFound
 * @member LoadFailed
 * @member RuntimeMissing
 * @member NotReady
 * @member NoPhonemes
 * @member SynthesisFailed
 * @member BufferTooSmall
 * @member WriteFailed
 * @member OutOfRange
 * @member Cancelled
 * @enum_end
 */

/**
 * @enum_partial PiperState
 * @member Waiting
 * @member Speaking
 * @member Finished
 * @member Cancelled
 * @member Failed
 * @enum_end
 */

/**
 * @enum_partial PiperEventType
 * @member Audio
 * @member Finished
 * @member Cancelled
 * @member Failed
 * @enum_end
 */

/**
 * @enum_partial PiperAccent
 * @member None
 * @member EnglishUS
 * @member EnglishGB
 * @member EnglishRP
 * @member SpanishES
 * @member SpanishLA
 * @member Letters
 * @enum_end
 */

/**
 * @enum_partial PiperViseme
 * @member Rest
 * @member Closed
 * @member Teeth
 * @member Tongue
 * @member Open
 * @member Wide
 * @member Mid
 * @member Round
 * @member Pucker
 * @member Narrow
 * @member Back
 * @enum_end
 */

