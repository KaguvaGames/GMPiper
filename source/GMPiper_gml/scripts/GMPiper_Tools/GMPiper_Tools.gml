// GMPiper: helpers in GML on top of the piper_* functions. Copy this script with the extension.

/// The options of piper_speak from a plain struct: piper_speak(voice, text, piper_speak_options({ speed: 1.2 }), f)
/// @param {Struct} _fields fields of PiperSpeakOptions
function piper_speak_options(_fields)
{
    return __piper_fill(new PiperSpeakOptions(), _fields);
}

/// The options of piper_voice_load from a plain struct
/// @param {Struct} _fields fields of PiperVoiceOptions
function piper_voice_options(_fields)
{
    return __piper_fill(new PiperVoiceOptions(), _fields);
}

/// @ignore
function __piper_mouth_at_rest()
{
    var _m = new PiperMouth();
    _m.viseme = PiperViseme.Rest;
    _m.open = 0;
    _m.wide = 0;
    _m.round = 0;
    _m.loudness = 0;
    _m.phoneme = -1;
    _m.word = -1;
    return _m;
}

/// @ignore
function __piper_fill(_options, _fields)
{
    if (is_undefined(_fields) || instanceof(_fields) == instanceof(_options)) return _fields;
    var _names = variable_struct_get_names(_fields);
    for (var _i = 0; _i < array_length(_names); _i++)
    {
        if (!variable_struct_exists(_options, _names[_i])) show_error("GMPiper: " + instanceof(_options) + " has no field called " + _names[_i], true);
        variable_struct_set(_options, _names[_i], variable_struct_get(_fields, _names[_i]));
    }
    return _options;
}

/// Buffers that a sound has played. GameMaker can still hold one for a moment after the sound was stopped, and deleting
/// it then is an error: they wait here for a second. Every PiperSpeaker empties it.
/// @ignore
function __piper_buffer_bin()
{
    static _bin = [];
    return _bin;
}

/// @ignore
function __piper_empty_bin()
{
    var _bin = __piper_buffer_bin();
    while (array_length(_bin) > 0 && current_time - _bin[0].since > 1000)
    {
        var _old = _bin[0];
        array_delete(_bin, 0, 1);
        try
        {
            buffer_delete(_old.buffer);
        }
        catch (_e)
        {
            // still in use: again in a second, for a minute
            _old.since = current_time;
            if (++_old.tries < 60) array_push(_bin, _old);
            return;
        }
    }
}

/// Makes or frees a play queue. In browsers GameMaker counts its queues wrong when one is freed before a later one, and
/// then two sounds can get the same queue: there the last one is always freed first, and the others wait for it.
/// @ignore
function __piper_queue_create(_rate)
{
    var _queue = audio_create_play_queue(buffer_s16, _rate, audio_mono);
    if (os_browser != browser_not_a_browser && _queue >= 0) array_push(__piper_web_queues(), { queue: _queue, used: true });
    return _queue;
}

/// @ignore
function __piper_queue_free(_queue)
{
    if (os_browser == browser_not_a_browser)
    {
        audio_free_play_queue(_queue);
        return;
    }
    var _all = __piper_web_queues();
    for (var _i = 0; _i < array_length(_all); _i++) if (_all[_i].queue == _queue) _all[_i].used = false;
    while (array_length(_all) > 0 && !array_last(_all).used) audio_free_play_queue(array_pop(_all).queue);
}

/// @ignore
function __piper_web_queues()
{
    static _all = [];
    return _all;
}

/// A character's voice: says text, plays it while it is being made, and knows the mouth and the word of this moment.
///
///     speaker = new PiperSpeaker(voice, { speed: 1.1 });   // Create
///     speaker.say("Hello there!");                         // whenever
///     speaker.update();                                    // Step, every frame
///     speaker.mouth.open, .wide, .round                    // Draw
///     speaker.destroy();                                   // Clean Up
///
/// The voice belongs to you: several speakers can use one voice, and destroy() doesn't free it.
/// @param {Real} _voice from piper_voice_load; it may still be loading
/// @param {Struct} _options fields of PiperSpeakOptions, in a plain struct or not, for everything this speaker says
function PiperSpeaker(_voice, _options = undefined) constructor
{
    voice = _voice;
    options = piper_speak_options(_options);
    gain = 1;                // of the sound; changes at once, also while it plays
    emitter = undefined;     // an audio emitter, to place the voice in the world
    priority = 10;
    prebuffer = 0.12;        // seconds of audio to have before it starts. More for slow devices
    on_end = undefined;      // function(finished): called when it has been heard to the end (true), or was stopped (false)

    // Read these. Seconds are from the start of what is being said
    utterance = 0;           // for piper_utterance_get_word and the others; it stays until the next say() or stop()
    time = 0;                // what is heard right now
    mouth = __piper_mouth_at_rest();
    word = -1;               // index of the word being said; in a pause, of the last one
    error_message = "";      // why the last say() failed, or ""

    __queue = -1;
    __sound = -1;
    __filled = 0;            // when the queue was made
    __rate = 0;
    __pieces = [];           // { buffer, finish }: GameMaker reads them while they play
    __total = 0;             // samples that were made
    __ready = 0;             // the same in seconds
    __complete = false;
    __talking = false;

    /// Says a text, after stopping what is being said. Returns the utterance, or a negative PiperStatus
    static say = function(_text, _options = undefined)
    {
        stop();
        error_message = "";
        var _u = piper_speak(voice, _text, is_undefined(_options) ? options : piper_speak_options(_options), method(self, __event));
        if (_u < 0)
        {
            error_message = piper_last_error();
            return _u;
        }
        utterance = _u;
        __talking = true;
        return _u;
    };

    /// Silence, at once
    static stop = function()
    {
        var _was = __talking;
        __talking = false;
        __close();
        if (utterance > 0)
        {
            // one that is still being made is freed when its last event comes
            piper_utterance_cancel(utterance);
            piper_utterance_free(utterance);
            utterance = 0;
        }
        time = 0;
        word = -1;
        mouth = __piper_mouth_at_rest();
        if (_was && on_end != undefined) on_end(false);
    };

    /// From say() until the last sound has been heard
    static is_talking = function() { return __talking; };

    /// Holds the voice, or lets it go on
    static pause = function(_paused)
    {
        if (__sound < 0) return;
        if (_paused) audio_pause_sound(__sound);
        else audio_resume_sound(__sound);
    };

    /// The PiperWord that is being said (in a pause: the last one), or undefined before the first
    static get_word = function()
    {
        if (utterance <= 0 || word < 0) return undefined;
        return piper_utterance_get_word(utterance, word);
    };

    /// Call it every frame
    static update = function()
    {
        __piper_empty_bin();
        if (!__talking) return;
        if (__sound >= 0 && !audio_is_playing(__sound) && !audio_is_paused(__sound)) __close_sound();  // it ran empty: a slow device
        if (__sound < 0)
        {
            var _left = __ready - time;
            if (__queue < 0 && _left > 0.02 && (__complete || _left >= prebuffer)) __fill();
            if (__queue >= 0) __start();
        }
        else if (!audio_is_paused(__sound))
        {
            audio_sound_gain(__sound, gain, 0);
            // GameMaker has no position for queues. The clock stops where the audio does
            time = min(time + delta_time / 1000000, __ready);
        }
        mouth = piper_utterance_get_mouth(utterance, time);
        if (mouth.word >= 0) word = mouth.word;
        while (array_length(__pieces) > 0 && __pieces[0].finish < time - 1)
        {
            __throw_away(__pieces[0]);
            array_delete(__pieces, 0, 1);
        }
        if (__complete && time >= __ready - 0.02)
        {
            __talking = false;
            mouth = __piper_mouth_at_rest();
            if (on_end != undefined) on_end(true);
        }
    };

    static destroy = function()
    {
        on_end = undefined;
        stop();
    };

    /// A new queue with everything from this moment on
    static __fill = function()
    {
        __queue = __piper_queue_create(__rate);
        __filled = current_time;
        __add(floor(time * __rate), __total);
    };

    static __start = function()
    {
        // browsers decode what was queued a moment later, and refuse to play a queue that is still empty
        var _web = os_browser != browser_not_a_browser;
        if (_web && current_time - __filled < 60) return;
        __sound = emitter == undefined ? audio_play_sound(__queue, priority, false) : audio_play_sound_on(emitter, __queue, false, priority);
        if (_web) __sound = __queue;    // the id that audio_play_sound returns for a queue means nothing there
        if (_web && !audio_is_playing(__sound))
        {
            __sound = -1;
            __filled = current_time;
            return;
        }
        audio_sound_gain(__sound, gain, 0);
    };

    /// Puts samples _from ... _to - 1 in the queue
    static __add = function(_from, _to)
    {
        var _bytes = (_to - _from) * 2;
        if (_bytes <= 0) return;
        var _b = buffer_create(_bytes, buffer_fixed, 2);
        piper_utterance_read(utterance, _from, _to - _from, _b, 0);
        buffer_set_used_size(_b, _bytes);
        audio_queue_sound(__queue, _b, 0, _bytes);
        array_push(__pieces, { buffer: _b, finish: _to / __rate });
    };

    static __throw_away = function(_piece)
    {
        array_push(__piper_buffer_bin(), { buffer: _piece.buffer, since: current_time, tries: 0 });
    };

    static __close_sound = function()
    {
        if (__sound >= 0) audio_stop_sound(__sound);
        if (__queue >= 0) __piper_queue_free(__queue);
        for (var _i = 0; _i < array_length(__pieces); _i++) __throw_away(__pieces[_i]);
        __sound = -1;
        __queue = -1;
        __pieces = [];
    };

    static __close = function()
    {
        __close_sound();
        __total = 0;
        __ready = 0;
        __complete = false;
    };

    static __event = function(_e)
    {
        if (_e.utterance != utterance)
        {
            // the end of something that stop() cancelled
            if (_e.event != PiperEventType.Audio) piper_utterance_free(_e.utterance);
            return;
        }
        switch (_e.event)
        {
            case PiperEventType.Audio:
                __rate = _e.sample_rate;
                __total = _e.total_samples;
                __ready = __total / __rate;
                if (__queue >= 0) __add(_e.first_sample, _e.first_sample + _e.sample_count);
                break;

            case PiperEventType.Finished:
                __complete = true;
                break;

            default:
                error_message = _e.error_message;
                __talking = false;
                if (on_end != undefined) on_end(false);
                break;
        }
    };
}

/// Everything an utterance has so far, in a new buffer: 16-bit samples, one channel. Delete it with buffer_delete.
/// Returns -1 when there is no audio. For a sound that can be played many times:
///     sound = audio_create_buffer_sound(buffer, buffer_s16, info.sample_rate, 0, buffer_get_size(buffer), audio_mono);
/// @param {Real} _utterance
function piper_utterance_to_buffer(_utterance)
{
    var _n = piper_utterance_get_info(_utterance).sample_count;
    if (_n <= 0) return -1;
    var _b = buffer_create(_n * 2, buffer_fixed, 2);
    piper_utterance_read(_utterance, 0, _n, _b, 0);
    buffer_set_used_size(_b, _n * 2);
    return _b;
}
