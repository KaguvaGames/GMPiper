// ##### extgen :: Auto-generated file do not edit!! #####

// #####################################################################
// # Macros
// #####################################################################

// #####################################################################
// # Enums
// #####################################################################

enum PiperStatus
{
    Ok = 0,
    InvalidHandle = -1,
    InvalidArgument = -2,
    FileNotFound = -3,
    LoadFailed = -4,
    RuntimeMissing = -5,
    NotReady = -6,
    NoPhonemes = -7,
    SynthesisFailed = -8,
    BufferTooSmall = -9,
    WriteFailed = -10,
    OutOfRange = -11,
    Cancelled = -12
}

enum PiperState
{
    Waiting = 0,
    Speaking = 1,
    Finished = 2,
    Cancelled = 3,
    Failed = 4
}

enum PiperEventType
{
    Audio = 0,
    Finished = 1,
    Cancelled = 2,
    Failed = 3
}

enum PiperAccent
{
    None = 0,
    EnglishUS = 1,
    EnglishGB = 2,
    EnglishRP = 3,
    SpanishES = 4,
    SpanishLA = 5,
    Letters = 6
}

enum PiperViseme
{
    Rest = 0,
    Closed = 1,
    Teeth = 2,
    Tongue = 3,
    Open = 4,
    Wide = 5,
    Mid = 6,
    Round = 7,
    Pucker = 8,
    Narrow = 9,
    Back = 10
}

// #####################################################################
// # Constructors
// #####################################################################

/**
 * @returns {Struct.PiperVoiceOptions}
 */
function PiperVoiceOptions() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 4257363909;

    self.config_path = undefined;
    self.threads = undefined;
    self.accent = undefined;

}

/**
 * @returns {Struct.PiperSpeakOptions}
 */
function PiperSpeakOptions() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 3175658533;

    self.speaker = undefined;
    self.speed = undefined;
    self.expressiveness = undefined;
    self.rhythm = undefined;
    self.volume = undefined;
    self.sentence_pause = undefined;
    self.seed = undefined;
    self.phonemes = undefined;

}

/**
 * @returns {Struct.PiperVoiceInfo}
 */
function PiperVoiceInfo() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 1728664997;

    self.voice = undefined;
    self.ready = undefined;
    self.status = undefined;
    self.error_message = undefined;
    self.language = undefined;
    self.accent = undefined;
    self.quality = undefined;
    self.sample_rate = undefined;
    self.speaker_count = undefined;
    self.streams = undefined;
    self.has_timings = undefined;
    self.load_ms = undefined;

}

/**
 * @returns {Struct.PiperEvent}
 */
function PiperEvent() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 3432862603;

    self.event = undefined;
    self.utterance = undefined;
    self.voice = undefined;
    self.status = undefined;
    self.error_message = undefined;
    self.first_sample = undefined;
    self.sample_count = undefined;
    self.total_samples = undefined;
    self.sample_rate = undefined;

}

/**
 * @returns {Struct.PiperUtteranceInfo}
 */
function PiperUtteranceInfo() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 850465744;

    self.utterance = undefined;
    self.voice = undefined;
    self.state = undefined;
    self.status = undefined;
    self.error_message = undefined;
    self.sample_count = undefined;
    self.sample_rate = undefined;
    self.seconds = undefined;
    self.phoneme_count = undefined;
    self.word_count = undefined;
    self.sentence_count = undefined;
    self.sentences_done = undefined;
    self.seed = undefined;
    self.first_audio_ms = undefined;
    self.total_ms = undefined;

}

/**
 * @returns {Struct.PiperPhoneme}
 */
function PiperPhoneme() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 111414549;

    self.found = undefined;
    self.symbol = undefined;
    self.start_time = undefined;
    self.end_time = undefined;
    self.word = undefined;
    self.viseme = undefined;

}

/**
 * @returns {Struct.PiperWord}
 */
function PiperWord() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 2399625873;

    self.found = undefined;
    self.word_text = undefined;
    self.text_position = undefined;
    self.text_length = undefined;
    self.spoken = undefined;
    self.start_time = undefined;
    self.end_time = undefined;

}

/**
 * @returns {Struct.PiperMouth}
 */
function PiperMouth() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 4080545392;

    self.viseme = undefined;
    self.open = undefined;
    self.wide = undefined;
    self.round = undefined;
    self.loudness = undefined;
    self.phoneme = undefined;
    self.word = undefined;

}

// #####################################################################
// # Codecs
// #####################################################################

/**
 * @func __PiperVoiceOptions_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.PiperVoiceOptions} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __PiperVoiceOptions_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: config_path, type: optional<String>
        if (is_undefined(self.config_path))
        {
            buffer_write(_buffer, buffer_bool, false);
        }
        else
        {
            buffer_write(_buffer, buffer_bool, true);
            if (!is_string(self.config_path)) show_error($"{_where} :: self.config_path expected string", true);
            buffer_write(_buffer, buffer_u32, string_byte_length(self.config_path));
            buffer_write(_buffer, buffer_string, self.config_path);
        }

        // field: threads, type: optional<Float64>
        if (is_undefined(self.threads))
        {
            buffer_write(_buffer, buffer_bool, false);
        }
        else
        {
            buffer_write(_buffer, buffer_bool, true);
            if (!is_numeric(self.threads)) show_error($"{_where} :: self.threads expected number", true);
            buffer_write(_buffer, buffer_f64, self.threads);
        }

        // field: accent, type: optional<Float64>
        if (is_undefined(self.accent))
        {
            buffer_write(_buffer, buffer_bool, false);
        }
        else
        {
            buffer_write(_buffer, buffer_bool, true);
            if (!is_numeric(self.accent)) show_error($"{_where} :: self.accent expected number", true);
            buffer_write(_buffer, buffer_f64, self.accent);
        }

    }
}

/**
 * @func __PiperVoiceOptions_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.PiperVoiceOptions}
 * @ignore
 */
function __PiperVoiceOptions_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new PiperVoiceOptions();
    with (_inst)
    {
        // field: config_path, type: optional<String>
        if (buffer_read(_buffer, buffer_bool))
        {
            buffer_read(_buffer, buffer_u32);
            self.config_path = buffer_read(_buffer, buffer_string);
        }
        else
        {
            self.config_path = undefined;
        }

        // field: threads, type: optional<Float64>
        if (buffer_read(_buffer, buffer_bool))
        {
            self.threads = buffer_read(_buffer, buffer_f64);
        }
        else
        {
            self.threads = undefined;
        }

        // field: accent, type: optional<Float64>
        if (buffer_read(_buffer, buffer_bool))
        {
            self.accent = buffer_read(_buffer, buffer_f64);
        }
        else
        {
            self.accent = undefined;
        }

    }

    return _inst;
}

/**
 * @func __PiperSpeakOptions_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.PiperSpeakOptions} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __PiperSpeakOptions_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: speaker, type: optional<Float64>
        if (is_undefined(self.speaker))
        {
            buffer_write(_buffer, buffer_bool, false);
        }
        else
        {
            buffer_write(_buffer, buffer_bool, true);
            if (!is_numeric(self.speaker)) show_error($"{_where} :: self.speaker expected number", true);
            buffer_write(_buffer, buffer_f64, self.speaker);
        }

        // field: speed, type: optional<Float64>
        if (is_undefined(self.speed))
        {
            buffer_write(_buffer, buffer_bool, false);
        }
        else
        {
            buffer_write(_buffer, buffer_bool, true);
            if (!is_numeric(self.speed)) show_error($"{_where} :: self.speed expected number", true);
            buffer_write(_buffer, buffer_f64, self.speed);
        }

        // field: expressiveness, type: optional<Float64>
        if (is_undefined(self.expressiveness))
        {
            buffer_write(_buffer, buffer_bool, false);
        }
        else
        {
            buffer_write(_buffer, buffer_bool, true);
            if (!is_numeric(self.expressiveness)) show_error($"{_where} :: self.expressiveness expected number", true);
            buffer_write(_buffer, buffer_f64, self.expressiveness);
        }

        // field: rhythm, type: optional<Float64>
        if (is_undefined(self.rhythm))
        {
            buffer_write(_buffer, buffer_bool, false);
        }
        else
        {
            buffer_write(_buffer, buffer_bool, true);
            if (!is_numeric(self.rhythm)) show_error($"{_where} :: self.rhythm expected number", true);
            buffer_write(_buffer, buffer_f64, self.rhythm);
        }

        // field: volume, type: optional<Float64>
        if (is_undefined(self.volume))
        {
            buffer_write(_buffer, buffer_bool, false);
        }
        else
        {
            buffer_write(_buffer, buffer_bool, true);
            if (!is_numeric(self.volume)) show_error($"{_where} :: self.volume expected number", true);
            buffer_write(_buffer, buffer_f64, self.volume);
        }

        // field: sentence_pause, type: optional<Float64>
        if (is_undefined(self.sentence_pause))
        {
            buffer_write(_buffer, buffer_bool, false);
        }
        else
        {
            buffer_write(_buffer, buffer_bool, true);
            if (!is_numeric(self.sentence_pause)) show_error($"{_where} :: self.sentence_pause expected number", true);
            buffer_write(_buffer, buffer_f64, self.sentence_pause);
        }

        // field: seed, type: optional<Float64>
        if (is_undefined(self.seed))
        {
            buffer_write(_buffer, buffer_bool, false);
        }
        else
        {
            buffer_write(_buffer, buffer_bool, true);
            if (!is_numeric(self.seed)) show_error($"{_where} :: self.seed expected number", true);
            buffer_write(_buffer, buffer_f64, self.seed);
        }

        // field: phonemes, type: optional<Bool>
        if (is_undefined(self.phonemes))
        {
            buffer_write(_buffer, buffer_bool, false);
        }
        else
        {
            buffer_write(_buffer, buffer_bool, true);
            if (!is_bool(self.phonemes)) show_error($"{_where} :: self.phonemes expected bool", true);
            buffer_write(_buffer, buffer_bool, self.phonemes);
        }

    }
}

/**
 * @func __PiperSpeakOptions_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.PiperSpeakOptions}
 * @ignore
 */
function __PiperSpeakOptions_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new PiperSpeakOptions();
    with (_inst)
    {
        // field: speaker, type: optional<Float64>
        if (buffer_read(_buffer, buffer_bool))
        {
            self.speaker = buffer_read(_buffer, buffer_f64);
        }
        else
        {
            self.speaker = undefined;
        }

        // field: speed, type: optional<Float64>
        if (buffer_read(_buffer, buffer_bool))
        {
            self.speed = buffer_read(_buffer, buffer_f64);
        }
        else
        {
            self.speed = undefined;
        }

        // field: expressiveness, type: optional<Float64>
        if (buffer_read(_buffer, buffer_bool))
        {
            self.expressiveness = buffer_read(_buffer, buffer_f64);
        }
        else
        {
            self.expressiveness = undefined;
        }

        // field: rhythm, type: optional<Float64>
        if (buffer_read(_buffer, buffer_bool))
        {
            self.rhythm = buffer_read(_buffer, buffer_f64);
        }
        else
        {
            self.rhythm = undefined;
        }

        // field: volume, type: optional<Float64>
        if (buffer_read(_buffer, buffer_bool))
        {
            self.volume = buffer_read(_buffer, buffer_f64);
        }
        else
        {
            self.volume = undefined;
        }

        // field: sentence_pause, type: optional<Float64>
        if (buffer_read(_buffer, buffer_bool))
        {
            self.sentence_pause = buffer_read(_buffer, buffer_f64);
        }
        else
        {
            self.sentence_pause = undefined;
        }

        // field: seed, type: optional<Float64>
        if (buffer_read(_buffer, buffer_bool))
        {
            self.seed = buffer_read(_buffer, buffer_f64);
        }
        else
        {
            self.seed = undefined;
        }

        // field: phonemes, type: optional<Bool>
        if (buffer_read(_buffer, buffer_bool))
        {
            self.phonemes = bool(buffer_read(_buffer, buffer_bool));
        }
        else
        {
            self.phonemes = undefined;
        }

    }

    return _inst;
}

/**
 * @func __PiperVoiceInfo_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.PiperVoiceInfo} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __PiperVoiceInfo_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: voice, type: Int32
        if (!is_numeric(self.voice)) show_error($"{_where} :: self.voice expected number", true);
        buffer_write(_buffer, buffer_s32, self.voice);

        // field: ready, type: Bool
        if (!is_bool(self.ready)) show_error($"{_where} :: self.ready expected bool", true);
        buffer_write(_buffer, buffer_bool, self.ready);

        // field: status, type: Int32
        if (!is_numeric(self.status)) show_error($"{_where} :: self.status expected number", true);
        buffer_write(_buffer, buffer_s32, self.status);

        // field: error_message, type: String
        if (!is_string(self.error_message)) show_error($"{_where} :: self.error_message expected string", true);
        buffer_write(_buffer, buffer_u32, string_byte_length(self.error_message));
        buffer_write(_buffer, buffer_string, self.error_message);

        // field: language, type: String
        if (!is_string(self.language)) show_error($"{_where} :: self.language expected string", true);
        buffer_write(_buffer, buffer_u32, string_byte_length(self.language));
        buffer_write(_buffer, buffer_string, self.language);

        // field: accent, type: Int32
        if (!is_numeric(self.accent)) show_error($"{_where} :: self.accent expected number", true);
        buffer_write(_buffer, buffer_s32, self.accent);

        // field: quality, type: String
        if (!is_string(self.quality)) show_error($"{_where} :: self.quality expected string", true);
        buffer_write(_buffer, buffer_u32, string_byte_length(self.quality));
        buffer_write(_buffer, buffer_string, self.quality);

        // field: sample_rate, type: Int32
        if (!is_numeric(self.sample_rate)) show_error($"{_where} :: self.sample_rate expected number", true);
        buffer_write(_buffer, buffer_s32, self.sample_rate);

        // field: speaker_count, type: Int32
        if (!is_numeric(self.speaker_count)) show_error($"{_where} :: self.speaker_count expected number", true);
        buffer_write(_buffer, buffer_s32, self.speaker_count);

        // field: streams, type: Bool
        if (!is_bool(self.streams)) show_error($"{_where} :: self.streams expected bool", true);
        buffer_write(_buffer, buffer_bool, self.streams);

        // field: has_timings, type: Bool
        if (!is_bool(self.has_timings)) show_error($"{_where} :: self.has_timings expected bool", true);
        buffer_write(_buffer, buffer_bool, self.has_timings);

        // field: load_ms, type: Float64
        if (!is_numeric(self.load_ms)) show_error($"{_where} :: self.load_ms expected number", true);
        buffer_write(_buffer, buffer_f64, self.load_ms);

    }
}

/**
 * @func __PiperVoiceInfo_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.PiperVoiceInfo}
 * @ignore
 */
function __PiperVoiceInfo_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new PiperVoiceInfo();
    with (_inst)
    {
        // field: voice, type: Int32
        self.voice = buffer_read(_buffer, buffer_s32);

        // field: ready, type: Bool
        self.ready = bool(buffer_read(_buffer, buffer_bool));

        // field: status, type: Int32
        self.status = buffer_read(_buffer, buffer_s32);

        // field: error_message, type: String
        buffer_read(_buffer, buffer_u32);
        self.error_message = buffer_read(_buffer, buffer_string);

        // field: language, type: String
        buffer_read(_buffer, buffer_u32);
        self.language = buffer_read(_buffer, buffer_string);

        // field: accent, type: Int32
        self.accent = buffer_read(_buffer, buffer_s32);

        // field: quality, type: String
        buffer_read(_buffer, buffer_u32);
        self.quality = buffer_read(_buffer, buffer_string);

        // field: sample_rate, type: Int32
        self.sample_rate = buffer_read(_buffer, buffer_s32);

        // field: speaker_count, type: Int32
        self.speaker_count = buffer_read(_buffer, buffer_s32);

        // field: streams, type: Bool
        self.streams = bool(buffer_read(_buffer, buffer_bool));

        // field: has_timings, type: Bool
        self.has_timings = bool(buffer_read(_buffer, buffer_bool));

        // field: load_ms, type: Float64
        self.load_ms = buffer_read(_buffer, buffer_f64);

    }

    return _inst;
}

/**
 * @func __PiperEvent_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.PiperEvent} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __PiperEvent_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: event, type: Int32
        if (!is_numeric(self.event)) show_error($"{_where} :: self.event expected number", true);
        buffer_write(_buffer, buffer_s32, self.event);

        // field: utterance, type: Int32
        if (!is_numeric(self.utterance)) show_error($"{_where} :: self.utterance expected number", true);
        buffer_write(_buffer, buffer_s32, self.utterance);

        // field: voice, type: Int32
        if (!is_numeric(self.voice)) show_error($"{_where} :: self.voice expected number", true);
        buffer_write(_buffer, buffer_s32, self.voice);

        // field: status, type: Int32
        if (!is_numeric(self.status)) show_error($"{_where} :: self.status expected number", true);
        buffer_write(_buffer, buffer_s32, self.status);

        // field: error_message, type: String
        if (!is_string(self.error_message)) show_error($"{_where} :: self.error_message expected string", true);
        buffer_write(_buffer, buffer_u32, string_byte_length(self.error_message));
        buffer_write(_buffer, buffer_string, self.error_message);

        // field: first_sample, type: Float64
        if (!is_numeric(self.first_sample)) show_error($"{_where} :: self.first_sample expected number", true);
        buffer_write(_buffer, buffer_f64, self.first_sample);

        // field: sample_count, type: Float64
        if (!is_numeric(self.sample_count)) show_error($"{_where} :: self.sample_count expected number", true);
        buffer_write(_buffer, buffer_f64, self.sample_count);

        // field: total_samples, type: Float64
        if (!is_numeric(self.total_samples)) show_error($"{_where} :: self.total_samples expected number", true);
        buffer_write(_buffer, buffer_f64, self.total_samples);

        // field: sample_rate, type: Int32
        if (!is_numeric(self.sample_rate)) show_error($"{_where} :: self.sample_rate expected number", true);
        buffer_write(_buffer, buffer_s32, self.sample_rate);

    }
}

/**
 * @func __PiperEvent_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.PiperEvent}
 * @ignore
 */
function __PiperEvent_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new PiperEvent();
    with (_inst)
    {
        // field: event, type: Int32
        self.event = buffer_read(_buffer, buffer_s32);

        // field: utterance, type: Int32
        self.utterance = buffer_read(_buffer, buffer_s32);

        // field: voice, type: Int32
        self.voice = buffer_read(_buffer, buffer_s32);

        // field: status, type: Int32
        self.status = buffer_read(_buffer, buffer_s32);

        // field: error_message, type: String
        buffer_read(_buffer, buffer_u32);
        self.error_message = buffer_read(_buffer, buffer_string);

        // field: first_sample, type: Float64
        self.first_sample = buffer_read(_buffer, buffer_f64);

        // field: sample_count, type: Float64
        self.sample_count = buffer_read(_buffer, buffer_f64);

        // field: total_samples, type: Float64
        self.total_samples = buffer_read(_buffer, buffer_f64);

        // field: sample_rate, type: Int32
        self.sample_rate = buffer_read(_buffer, buffer_s32);

    }

    return _inst;
}

/**
 * @func __PiperUtteranceInfo_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.PiperUtteranceInfo} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __PiperUtteranceInfo_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: utterance, type: Int32
        if (!is_numeric(self.utterance)) show_error($"{_where} :: self.utterance expected number", true);
        buffer_write(_buffer, buffer_s32, self.utterance);

        // field: voice, type: Int32
        if (!is_numeric(self.voice)) show_error($"{_where} :: self.voice expected number", true);
        buffer_write(_buffer, buffer_s32, self.voice);

        // field: state, type: Int32
        if (!is_numeric(self.state)) show_error($"{_where} :: self.state expected number", true);
        buffer_write(_buffer, buffer_s32, self.state);

        // field: status, type: Int32
        if (!is_numeric(self.status)) show_error($"{_where} :: self.status expected number", true);
        buffer_write(_buffer, buffer_s32, self.status);

        // field: error_message, type: String
        if (!is_string(self.error_message)) show_error($"{_where} :: self.error_message expected string", true);
        buffer_write(_buffer, buffer_u32, string_byte_length(self.error_message));
        buffer_write(_buffer, buffer_string, self.error_message);

        // field: sample_count, type: Float64
        if (!is_numeric(self.sample_count)) show_error($"{_where} :: self.sample_count expected number", true);
        buffer_write(_buffer, buffer_f64, self.sample_count);

        // field: sample_rate, type: Int32
        if (!is_numeric(self.sample_rate)) show_error($"{_where} :: self.sample_rate expected number", true);
        buffer_write(_buffer, buffer_s32, self.sample_rate);

        // field: seconds, type: Float64
        if (!is_numeric(self.seconds)) show_error($"{_where} :: self.seconds expected number", true);
        buffer_write(_buffer, buffer_f64, self.seconds);

        // field: phoneme_count, type: Int32
        if (!is_numeric(self.phoneme_count)) show_error($"{_where} :: self.phoneme_count expected number", true);
        buffer_write(_buffer, buffer_s32, self.phoneme_count);

        // field: word_count, type: Int32
        if (!is_numeric(self.word_count)) show_error($"{_where} :: self.word_count expected number", true);
        buffer_write(_buffer, buffer_s32, self.word_count);

        // field: sentence_count, type: Int32
        if (!is_numeric(self.sentence_count)) show_error($"{_where} :: self.sentence_count expected number", true);
        buffer_write(_buffer, buffer_s32, self.sentence_count);

        // field: sentences_done, type: Int32
        if (!is_numeric(self.sentences_done)) show_error($"{_where} :: self.sentences_done expected number", true);
        buffer_write(_buffer, buffer_s32, self.sentences_done);

        // field: seed, type: Float64
        if (!is_numeric(self.seed)) show_error($"{_where} :: self.seed expected number", true);
        buffer_write(_buffer, buffer_f64, self.seed);

        // field: first_audio_ms, type: Float64
        if (!is_numeric(self.first_audio_ms)) show_error($"{_where} :: self.first_audio_ms expected number", true);
        buffer_write(_buffer, buffer_f64, self.first_audio_ms);

        // field: total_ms, type: Float64
        if (!is_numeric(self.total_ms)) show_error($"{_where} :: self.total_ms expected number", true);
        buffer_write(_buffer, buffer_f64, self.total_ms);

    }
}

/**
 * @func __PiperUtteranceInfo_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.PiperUtteranceInfo}
 * @ignore
 */
function __PiperUtteranceInfo_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new PiperUtteranceInfo();
    with (_inst)
    {
        // field: utterance, type: Int32
        self.utterance = buffer_read(_buffer, buffer_s32);

        // field: voice, type: Int32
        self.voice = buffer_read(_buffer, buffer_s32);

        // field: state, type: Int32
        self.state = buffer_read(_buffer, buffer_s32);

        // field: status, type: Int32
        self.status = buffer_read(_buffer, buffer_s32);

        // field: error_message, type: String
        buffer_read(_buffer, buffer_u32);
        self.error_message = buffer_read(_buffer, buffer_string);

        // field: sample_count, type: Float64
        self.sample_count = buffer_read(_buffer, buffer_f64);

        // field: sample_rate, type: Int32
        self.sample_rate = buffer_read(_buffer, buffer_s32);

        // field: seconds, type: Float64
        self.seconds = buffer_read(_buffer, buffer_f64);

        // field: phoneme_count, type: Int32
        self.phoneme_count = buffer_read(_buffer, buffer_s32);

        // field: word_count, type: Int32
        self.word_count = buffer_read(_buffer, buffer_s32);

        // field: sentence_count, type: Int32
        self.sentence_count = buffer_read(_buffer, buffer_s32);

        // field: sentences_done, type: Int32
        self.sentences_done = buffer_read(_buffer, buffer_s32);

        // field: seed, type: Float64
        self.seed = buffer_read(_buffer, buffer_f64);

        // field: first_audio_ms, type: Float64
        self.first_audio_ms = buffer_read(_buffer, buffer_f64);

        // field: total_ms, type: Float64
        self.total_ms = buffer_read(_buffer, buffer_f64);

    }

    return _inst;
}

/**
 * @func __PiperPhoneme_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.PiperPhoneme} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __PiperPhoneme_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: found, type: Bool
        if (!is_bool(self.found)) show_error($"{_where} :: self.found expected bool", true);
        buffer_write(_buffer, buffer_bool, self.found);

        // field: symbol, type: String
        if (!is_string(self.symbol)) show_error($"{_where} :: self.symbol expected string", true);
        buffer_write(_buffer, buffer_u32, string_byte_length(self.symbol));
        buffer_write(_buffer, buffer_string, self.symbol);

        // field: start_time, type: Float64
        if (!is_numeric(self.start_time)) show_error($"{_where} :: self.start_time expected number", true);
        buffer_write(_buffer, buffer_f64, self.start_time);

        // field: end_time, type: Float64
        if (!is_numeric(self.end_time)) show_error($"{_where} :: self.end_time expected number", true);
        buffer_write(_buffer, buffer_f64, self.end_time);

        // field: word, type: Int32
        if (!is_numeric(self.word)) show_error($"{_where} :: self.word expected number", true);
        buffer_write(_buffer, buffer_s32, self.word);

        // field: viseme, type: Int32
        if (!is_numeric(self.viseme)) show_error($"{_where} :: self.viseme expected number", true);
        buffer_write(_buffer, buffer_s32, self.viseme);

    }
}

/**
 * @func __PiperPhoneme_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.PiperPhoneme}
 * @ignore
 */
function __PiperPhoneme_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new PiperPhoneme();
    with (_inst)
    {
        // field: found, type: Bool
        self.found = bool(buffer_read(_buffer, buffer_bool));

        // field: symbol, type: String
        buffer_read(_buffer, buffer_u32);
        self.symbol = buffer_read(_buffer, buffer_string);

        // field: start_time, type: Float64
        self.start_time = buffer_read(_buffer, buffer_f64);

        // field: end_time, type: Float64
        self.end_time = buffer_read(_buffer, buffer_f64);

        // field: word, type: Int32
        self.word = buffer_read(_buffer, buffer_s32);

        // field: viseme, type: Int32
        self.viseme = buffer_read(_buffer, buffer_s32);

    }

    return _inst;
}

/**
 * @func __PiperWord_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.PiperWord} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __PiperWord_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: found, type: Bool
        if (!is_bool(self.found)) show_error($"{_where} :: self.found expected bool", true);
        buffer_write(_buffer, buffer_bool, self.found);

        // field: word_text, type: String
        if (!is_string(self.word_text)) show_error($"{_where} :: self.word_text expected string", true);
        buffer_write(_buffer, buffer_u32, string_byte_length(self.word_text));
        buffer_write(_buffer, buffer_string, self.word_text);

        // field: text_position, type: Int32
        if (!is_numeric(self.text_position)) show_error($"{_where} :: self.text_position expected number", true);
        buffer_write(_buffer, buffer_s32, self.text_position);

        // field: text_length, type: Int32
        if (!is_numeric(self.text_length)) show_error($"{_where} :: self.text_length expected number", true);
        buffer_write(_buffer, buffer_s32, self.text_length);

        // field: spoken, type: Bool
        if (!is_bool(self.spoken)) show_error($"{_where} :: self.spoken expected bool", true);
        buffer_write(_buffer, buffer_bool, self.spoken);

        // field: start_time, type: Float64
        if (!is_numeric(self.start_time)) show_error($"{_where} :: self.start_time expected number", true);
        buffer_write(_buffer, buffer_f64, self.start_time);

        // field: end_time, type: Float64
        if (!is_numeric(self.end_time)) show_error($"{_where} :: self.end_time expected number", true);
        buffer_write(_buffer, buffer_f64, self.end_time);

    }
}

/**
 * @func __PiperWord_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.PiperWord}
 * @ignore
 */
function __PiperWord_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new PiperWord();
    with (_inst)
    {
        // field: found, type: Bool
        self.found = bool(buffer_read(_buffer, buffer_bool));

        // field: word_text, type: String
        buffer_read(_buffer, buffer_u32);
        self.word_text = buffer_read(_buffer, buffer_string);

        // field: text_position, type: Int32
        self.text_position = buffer_read(_buffer, buffer_s32);

        // field: text_length, type: Int32
        self.text_length = buffer_read(_buffer, buffer_s32);

        // field: spoken, type: Bool
        self.spoken = bool(buffer_read(_buffer, buffer_bool));

        // field: start_time, type: Float64
        self.start_time = buffer_read(_buffer, buffer_f64);

        // field: end_time, type: Float64
        self.end_time = buffer_read(_buffer, buffer_f64);

    }

    return _inst;
}

/**
 * @func __PiperMouth_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.PiperMouth} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __PiperMouth_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: viseme, type: Int32
        if (!is_numeric(self.viseme)) show_error($"{_where} :: self.viseme expected number", true);
        buffer_write(_buffer, buffer_s32, self.viseme);

        // field: open, type: Float64
        if (!is_numeric(self.open)) show_error($"{_where} :: self.open expected number", true);
        buffer_write(_buffer, buffer_f64, self.open);

        // field: wide, type: Float64
        if (!is_numeric(self.wide)) show_error($"{_where} :: self.wide expected number", true);
        buffer_write(_buffer, buffer_f64, self.wide);

        // field: round, type: Float64
        if (!is_numeric(self.round)) show_error($"{_where} :: self.round expected number", true);
        buffer_write(_buffer, buffer_f64, self.round);

        // field: loudness, type: Float64
        if (!is_numeric(self.loudness)) show_error($"{_where} :: self.loudness expected number", true);
        buffer_write(_buffer, buffer_f64, self.loudness);

        // field: phoneme, type: Int32
        if (!is_numeric(self.phoneme)) show_error($"{_where} :: self.phoneme expected number", true);
        buffer_write(_buffer, buffer_s32, self.phoneme);

        // field: word, type: Int32
        if (!is_numeric(self.word)) show_error($"{_where} :: self.word expected number", true);
        buffer_write(_buffer, buffer_s32, self.word);

    }
}

/**
 * @func __PiperMouth_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.PiperMouth}
 * @ignore
 */
function __PiperMouth_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new PiperMouth();
    with (_inst)
    {
        // field: viseme, type: Int32
        self.viseme = buffer_read(_buffer, buffer_s32);

        // field: open, type: Float64
        self.open = buffer_read(_buffer, buffer_f64);

        // field: wide, type: Float64
        self.wide = buffer_read(_buffer, buffer_f64);

        // field: round, type: Float64
        self.round = buffer_read(_buffer, buffer_f64);

        // field: loudness, type: Float64
        self.loudness = buffer_read(_buffer, buffer_f64);

        // field: phoneme, type: Int32
        self.phoneme = buffer_read(_buffer, buffer_s32);

        // field: word, type: Int32
        self.word = buffer_read(_buffer, buffer_s32);

    }

    return _inst;
}

// #####################################################################
// # Functions
// #####################################################################

// Skipping function piper_get_version (no wrapper is required)


// Skipping function piper_get_runtime_version (no wrapper is required)


// Skipping function piper_get_availability (no wrapper is required)


// Skipping function piper_shutdown (no wrapper is required)


// Skipping function piper_last_error (no wrapper is required)


/**
 * @param {String} _model_path
 * @param {Struct.PiperVoiceOptions} _options
 * @param {Function} _callback
 * @returns {Real}
 */
function piper_voice_load(_model_path, _options, _callback)
{
    var __available__ = __GMPiper_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMPiper_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _model_path, type: String
    if (!is_string(_model_path)) show_error($"{_GMFUNCTION_} :: _model_path expected string", true);
    buffer_write(__args_buffer__, buffer_u32, string_byte_length(_model_path));
    buffer_write(__args_buffer__, buffer_string, _model_path);

    // param: _options, type: optional<struct PiperVoiceOptions>
    if (is_undefined(_options))
    {
        buffer_write(__args_buffer__, buffer_bool, false);
    }
    else
    {
        buffer_write(__args_buffer__, buffer_bool, true);
        if (_options.__uid != 4257363909) show_error($"{_GMFUNCTION_} :: _options expected PiperVoiceOptions", true);
        __PiperVoiceOptions_encode(_options, __args_buffer__, buffer_tell(__args_buffer__), _GMFUNCTION_);
    }

    // param: _callback, type: Function
    if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
    var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
    buffer_write(__args_buffer__, buffer_u64, _callback_handle);

    var __return_value__ = __piper_voice_load(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

/**
 * @param {Id.Buffer} _model
 * @param {Real} _offset
 * @param {Real} _size
 * @param {String} _config_json
 * @param {Struct.PiperVoiceOptions} _options
 * @param {Function} _callback
 * @returns {Real}
 */
function piper_voice_load_buffer(_model, _offset, _size, _config_json, _options, _callback)
{
    var __available__ = __GMPiper_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMPiper_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _model, type: Buffer
    if (!buffer_exists(_model)) show_error($"{_GMFUNCTION_} :: _model expected Id.Buffer", true);
    __GMPiper_queue_buffer(buffer_get_address(_model), buffer_get_size(_model));

    // param: _offset, type: Int32
    if (!is_numeric(_offset)) show_error($"{_GMFUNCTION_} :: _offset expected number", true);
    buffer_write(__args_buffer__, buffer_s32, _offset);

    // param: _size, type: Int32
    if (!is_numeric(_size)) show_error($"{_GMFUNCTION_} :: _size expected number", true);
    buffer_write(__args_buffer__, buffer_s32, _size);

    // param: _config_json, type: String
    if (!is_string(_config_json)) show_error($"{_GMFUNCTION_} :: _config_json expected string", true);
    buffer_write(__args_buffer__, buffer_u32, string_byte_length(_config_json));
    buffer_write(__args_buffer__, buffer_string, _config_json);

    // param: _options, type: optional<struct PiperVoiceOptions>
    if (is_undefined(_options))
    {
        buffer_write(__args_buffer__, buffer_bool, false);
    }
    else
    {
        buffer_write(__args_buffer__, buffer_bool, true);
        if (_options.__uid != 4257363909) show_error($"{_GMFUNCTION_} :: _options expected PiperVoiceOptions", true);
        __PiperVoiceOptions_encode(_options, __args_buffer__, buffer_tell(__args_buffer__), _GMFUNCTION_);
    }

    // param: _callback, type: Function
    if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
    var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
    buffer_write(__args_buffer__, buffer_u64, _callback_handle);

    var __return_value__ = __piper_voice_load_buffer(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function piper_voice_free (no wrapper is required)


// Skipping function piper_voice_is_ready (no wrapper is required)


/**
 * @param {Real} _voice
 * @returns {Struct.PiperVoiceInfo}
 */
function piper_voice_get_info(_voice)
{
    var __available__ = __GMPiper_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __piper_voice_get_info(_voice, buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));

    var __result__ = undefined;
    __result__ = __PiperVoiceInfo_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    return __result__;
}

// Skipping function piper_voice_get_speaker_name (no wrapper is required)


// Skipping function piper_voice_find_speaker (no wrapper is required)


/**
 * @param {Real} _voice
 * @param {String} _text
 * @param {Struct.PiperSpeakOptions} _options
 * @param {Function} _callback
 * @returns {Real}
 */
function piper_speak(_voice, _text, _options, _callback)
{
    var __available__ = __GMPiper_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMPiper_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _voice, type: Int32
    if (!is_numeric(_voice)) show_error($"{_GMFUNCTION_} :: _voice expected number", true);
    buffer_write(__args_buffer__, buffer_s32, _voice);

    // param: _text, type: String
    if (!is_string(_text)) show_error($"{_GMFUNCTION_} :: _text expected string", true);
    buffer_write(__args_buffer__, buffer_u32, string_byte_length(_text));
    buffer_write(__args_buffer__, buffer_string, _text);

    // param: _options, type: optional<struct PiperSpeakOptions>
    if (is_undefined(_options))
    {
        buffer_write(__args_buffer__, buffer_bool, false);
    }
    else
    {
        buffer_write(__args_buffer__, buffer_bool, true);
        if (_options.__uid != 3175658533) show_error($"{_GMFUNCTION_} :: _options expected PiperSpeakOptions", true);
        __PiperSpeakOptions_encode(_options, __args_buffer__, buffer_tell(__args_buffer__), _GMFUNCTION_);
    }

    // param: _callback, type: Function
    if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
    var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
    buffer_write(__args_buffer__, buffer_u64, _callback_handle);

    var __return_value__ = __piper_speak(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function piper_utterance_cancel (no wrapper is required)


// Skipping function piper_cancel_all (no wrapper is required)


// Skipping function piper_utterance_free (no wrapper is required)


// Skipping function piper_utterance_is_valid (no wrapper is required)


/**
 * @param {Real} _utterance
 * @returns {Struct.PiperUtteranceInfo}
 */
function piper_utterance_get_info(_utterance)
{
    var __available__ = __GMPiper_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __piper_utterance_get_info(_utterance, buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));

    var __result__ = undefined;
    __result__ = __PiperUtteranceInfo_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    return __result__;
}

/**
 * @param {Real} _utterance
 * @param {Real} _first_sample
 * @param {Real} _sample_count
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Real}
 */
function piper_utterance_read(_utterance, _first_sample, _sample_count, _buffer, _offset)
{
    var __available__ = __GMPiper_is_available();
    if (!__available__) return;

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _utterance, type: Int32
    if (!is_numeric(_utterance)) show_error($"{_GMFUNCTION_} :: _utterance expected number", true);
    buffer_write(__args_buffer__, buffer_s32, _utterance);

    // param: _first_sample, type: Float64
    if (!is_numeric(_first_sample)) show_error($"{_GMFUNCTION_} :: _first_sample expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _first_sample);

    // param: _sample_count, type: Float64
    if (!is_numeric(_sample_count)) show_error($"{_GMFUNCTION_} :: _sample_count expected number", true);
    buffer_write(__args_buffer__, buffer_f64, _sample_count);

    // param: _buffer, type: Buffer
    if (!buffer_exists(_buffer)) show_error($"{_GMFUNCTION_} :: _buffer expected Id.Buffer", true);
    __GMPiper_queue_buffer(buffer_get_address(_buffer), buffer_get_size(_buffer));

    // param: _offset, type: Int32
    if (!is_numeric(_offset)) show_error($"{_GMFUNCTION_} :: _offset expected number", true);
    buffer_write(__args_buffer__, buffer_s32, _offset);

    var __return_value__ = __piper_utterance_read(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function piper_utterance_save_wav (no wrapper is required)


/**
 * @param {Real} _utterance
 * @param {Real} _index
 * @returns {Struct.PiperPhoneme}
 */
function piper_utterance_get_phoneme(_utterance, _index)
{
    var __available__ = __GMPiper_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __piper_utterance_get_phoneme(_utterance, _index, buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));

    var __result__ = undefined;
    __result__ = __PiperPhoneme_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    return __result__;
}

/**
 * @param {Real} _utterance
 * @param {Real} _index
 * @returns {Struct.PiperWord}
 */
function piper_utterance_get_word(_utterance, _index)
{
    var __available__ = __GMPiper_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __piper_utterance_get_word(_utterance, _index, buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));

    var __result__ = undefined;
    __result__ = __PiperWord_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    return __result__;
}

/**
 * @param {Real} _utterance
 * @param {Real} _seconds
 * @returns {Struct.PiperMouth}
 */
function piper_utterance_get_mouth(_utterance, _seconds)
{
    var __available__ = __GMPiper_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __piper_utterance_get_mouth(_utterance, _seconds, buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));

    var __result__ = undefined;
    __result__ = __PiperMouth_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    return __result__;
}

// Skipping function piper_phonemize (no wrapper is required)


// Skipping function piper_dictionary_set (no wrapper is required)


// Skipping function piper_dictionary_clear (no wrapper is required)


/// @ignore
function __GMPiper_get_decoders()
{
    static __decoders__ = [
        __PiperVoiceOptions_decode,
        __PiperSpeakOptions_decode,
        __PiperVoiceInfo_decode,
        __PiperEvent_decode,
        __PiperUtteranceInfo_decode,
        __PiperPhoneme_decode,
        __PiperWord_decode,
        __PiperMouth_decode
    ];
    return __decoders__;
}
/// @ignore
function __GMPiper_get_dispatcher()
{
    static __dispatcher__ = new __GMNativeFunctionDispatcher(__GMPiper_invocation_handler, __GMPiper_get_decoders());
    return __dispatcher__;
}
/// @ignore
function __GMPiper_is_available()
{
    static __available__ = extension_exists("GMPiper");
    return __available__;
}
// #####################################################################
// # Exports
// #####################################################################

#export PiperStatus, PiperState, PiperEventType, PiperAccent, PiperViseme, PiperVoiceOptions, PiperSpeakOptions, PiperVoiceInfo, PiperEvent, PiperUtteranceInfo, PiperPhoneme, PiperWord, PiperMouth, piper_voice_load, piper_voice_load_buffer, piper_voice_get_info, piper_speak, piper_utterance_get_info, piper_utterance_read, piper_utterance_get_phoneme, piper_utterance_get_word, piper_utterance_get_mouth
