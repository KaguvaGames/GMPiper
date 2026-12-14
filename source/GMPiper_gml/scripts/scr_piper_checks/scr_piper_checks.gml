// GMPiper demo: the self-test. PiperChecks runs its steps over many frames (voices load and speech arrives later).
// Every check logs "PASS name" or "FAIL name: detail". The texts are fixed and the seeds too, so the numbers are known.

function PiperChecks() constructor
{
    step = 0;
    frames = 0;
    started = current_time;
    global.piper_heard_at = current_time;   // when the last piece of audio came: a slow computer is not a hang
    done = false;
    voices = {};
    infos = {};
    waiting = 0;
    jobs = {};       // name -> what came through the callback
    slowest = 0;     // longest frame while speech is being made, in ms
    sum_frames = 0;
    count_frames = 0;
    player = undefined;
    player_data = {};

    // seconds: the length with rhythm 0
    var _en = "Good morning, captain! The old lighthouse needs three new lamps.";
    var _es = "¡Buenos días, capitán! El viejo faro necesita tres lámparas nuevas.";
    table = [
        { name: "en_US-joe-medium", accent: PiperAccent.EnglishUS, speakers: 1, rate: 22050, quality: "medium", speaker: 0, seconds: 4.54, text: _en },
        { name: "en_US-kristin-medium", accent: PiperAccent.EnglishGB, speakers: 1, rate: 22050, quality: "medium", speaker: 0, seconds: 3.97, text: _en },
        { name: "en_GB-vctk-medium", accent: PiperAccent.EnglishRP, speakers: 109, rate: 22050, quality: "medium", speaker: 5, seconds: 3.96, text: _en },
        { name: "es_ES-davefx-medium", accent: PiperAccent.SpanishES, speakers: 1, rate: 22050, quality: "medium", speaker: 0, seconds: 5.1, text: _es },
        { name: "es_ES-carlfm-x_low", accent: PiperAccent.SpanishES, speakers: 1, rate: 16000, quality: "x_low", speaker: 0, seconds: 3.77, text: _es },
    ];
    main_voice = "en_US-joe-medium";
    small = "es_ES-carlfm-x_low";

    static load = function(_key, _path, _options = undefined)
    {
        waiting++;
        var _me = self;  // inside { } self would be the new struct
        var _ctx = { owner: _me, key: _key };
        var _v = piper_voice_load(_path, piper_voice_options(_options), method(_ctx, function(_i)
        {
            global.piper_heard_at = current_time;
            owner.waiting--;
            owner.infos[$ key] = _i;
        }));
        voices[$ _key] = _v;
        return _v;
    };

    /// Speaks and collects every event under a name
    static speak = function(_name, _voice, _text, _options = undefined)
    {
        var _me = self;
        var _j = { owner: _me, utterance: 0, events: 0, next: 0, gaps: 0, ends: 0, last: -1, status: 0, error: "", after_end: 0, rate: 0, total: 0, joins: [] };
        jobs[$ _name] = _j;
        waiting++;
        _j.utterance = piper_speak(_voice, _text, piper_speak_options(_options), method(_j, function(_e)
        {
            if (ends > 0) after_end++;
            if (_e.event == PiperEventType.Audio)
            {
                events++;
                global.piper_heard_at = current_time;
                if (_e.first_sample > 0) array_push(joins, _e.first_sample);
                if (_e.first_sample != next) gaps++;
                next = _e.first_sample + _e.sample_count;
                rate = _e.sample_rate;
                return;
            }
            ends++;
            last = _e.event;
            status = _e.status;
            error = _e.error_message;
            total = _e.total_samples;
            if (ends == 1) owner.waiting--;
        }));
        if (_j.utterance < 0)
        {
            waiting--;
            piper_check("speak " + _name, false, piper_last_error());
        }
        return _j;
    };

    /// The audio of a job: sha1, rms, peak, longest quiet stretch, seconds
    static measure = function(_name)
    {
        var _b = piper_utterance_to_buffer(jobs[$ _name].utterance);
        if (_b < 0) return { sha: "", rms: 0, peak: 0, quiet: 999, seconds: 0, samples: 0, dc: 0, jump: 0 };
        var _n = buffer_get_size(_b) div 2, _rate = jobs[$ _name].rate, _block = _rate div 50;
        var _sum = 0, _peak = 0, _quiet = 0, _run = 0, _dc = 0, _heard = false, _before = 0, _jump = 0, _hash = 7, _web = os_browser != browser_not_a_browser;
        buffer_seek(_b, buffer_seek_start, 0);
        for (var _i = 0; _i + _block <= _n; _i += _block)
        {
            var _p = 0;
            repeat (_block)
            {
                var _s = buffer_read(_b, buffer_s16);
                _p += _s * _s;
                _dc += _s;
                _peak = max(_peak, abs(_s));
                _jump = max(_jump, abs(_s - _before));
                _before = _s;
                if (_web) _hash = (_hash * 31 + _s + 32768) mod 1000000007;
            }
            _sum += _p;
            if (sqrt(_p / _block) < 100) _run += _block;
            else
            {
                if (_heard) _quiet = max(_quiet, _run);  // silence before the first sound is not counted
                _run = 0;
                _heard = true;
            }
        }
        var _r = { sha: _web ? "w" + string(_hash) : buffer_sha1(_b, 0, _n * 2),  // buffer_sha1 overflows the stack in browsers
                    rms: sqrt(_sum / max(1, _n)), peak: _peak, quiet: _quiet / _rate, seconds: _n / _rate, samples: _n, dc: _dc / max(1, _n), jump: _jump };
        buffer_delete(_b);
        return _r;
    };

    static update = function()
    {
        if (done) return;
        frames++;
        if (waiting > 0 && step > 2)
        {
            slowest = max(slowest, delta_time / 1000);
            sum_frames += delta_time / 1000;
            count_frames++;
        }
        if (current_time - max(started, global.piper_heard_at) > 240000)
        {
            var _open = "", _names = variable_struct_get_names(jobs);
            for (var _i = 0; _i < array_length(_names); _i++)
            {
                var _j = jobs[$ _names[_i]], _s = piper_utterance_get_info(_j.utterance);
                if (_j.ends == 0) _open += " / " + _names[_i] + ": state " + string(_s.state) + ", " + string(_s.sentences_done) + " sentences, " + string(_s.sample_count) + " samples";
            }
            piper_check("step " + string(step) + " finished in time", false, "waiting=" + string(waiting) + _open);
            done = true;
            return;
        }
        switch (step)
        {
            case 0: check_library(); check_text(); check_arguments(); __next(); break;
            case 1: start_voices(); __next(); break;
            case 2: if (waiting == 0) { check_voices(); __next(); } break;
            case 3: start_speech(); __next(); break;
            case 4: if (waiting == 0) { check_speech(); __next(); } break;
            case 5: start_options(); __next(); break;
            case 6: if (waiting == 0) { check_options(); __next(); } break;
            case 7: start_cancel(); __next(); break;
            case 8: if (update_cancel()) { check_cancel(); __next(); } break;
            case 9: start_memory(); __next(); break;
            case 10: if (update_memory()) { check_memory(); __next(); } break;
            case 11: start_player(); __next(); break;
            case 12: if (update_player()) __next(); break;
            case 13: start_end(); __next(); break;
            case 14: if (waiting == 0) { check_end(); __next(); } break;
            default: done = true; break;
        }
    };

    static __next = function()
    {
        step++;
        frames = 0;
        started = current_time;
    };

    static check_library = function()
    {
        piper_check_eq("extension version", piper_get_version(), "1.0.0");
        piper_check("availability", piper_get_availability() == PiperStatus.Ok, piper_last_error());
        piper_check_eq("runtime version", piper_get_runtime_version(), "1.23.2");
    };

    /// Text to phonemes needs no voice
    static check_text = function()
    {
        var _same = function(_name, _accent, _a, _b)
        {
            piper_check_eq("text: " + _name, piper_phonemize(_a, _accent), piper_phonemize(_b, _accent));
        };
        var _us = PiperAccent.EnglishUS, _spain = PiperAccent.SpanishES;
        piper_check_eq("text: hello world", piper_phonemize("Hello world.", _us), "həlˈoʊ wˈɜːld.");
        piper_check_eq("text: hola mundo", piper_phonemize("Hola mundo.", _spain), "ˈola mˈundo.");
        _same("numbers", _us, "I have 21 cats and 3.5 dogs.", "I have twenty one cats and three point five dogs.");
        _same("thousands", _us, "It is 1,250 metres.", "It is one thousand two hundred fifty metres.");
        _same("money", _us, "It costs $3.50 now.", "It costs three dollars and fifty cents now.");
        _same("time", _us, "Come at 7:45 please.", "Come at seven forty five please.");
        _same("title", _us, "Dr. Smith is here.", "Doctor Smith is here.");
        _same("Spanish numbers", _spain, "Tengo 31 gatos.", "Tengo treinta y un gatos.");
        _same("Spanish thousands", _spain, "Son 1.250 metros.", "Son mil doscientos cincuenta metros.");
        piper_check("text: the accent matters", piper_phonemize("car", _us) != piper_phonemize("car", PiperAccent.EnglishRP));
        piper_check("text: Spain says z as in think", string_pos("θ", piper_phonemize("zapato", _spain)) > 0 && string_pos("θ", piper_phonemize("zapato", PiperAccent.SpanishLA)) == 0);
        piper_check("text: a word nobody knows", string_length(piper_phonemize("Blorptangle", _us)) > 6, piper_phonemize("Blorptangle", _us));
        piper_check_eq("text: a wrong accent", piper_phonemize("hello", 99), "");
        piper_check_eq("text: empty", piper_phonemize("", _us), "");
        piper_check_eq("dictionary: set", piper_dictionary_set("Nightseek", "nˈaɪtsiːk"), PiperStatus.Ok);
        piper_check("dictionary: is used, capitals do not matter", string_pos("nˈaɪtsiːk", piper_phonemize("Play NIGHTSEEK now", _us)) > 0, piper_phonemize("Play NIGHTSEEK now", _us));
        piper_check_eq("dictionary: two words are refused", piper_dictionary_set("two words", "x"), PiperStatus.InvalidArgument);
        piper_dictionary_set("car", "bˈus");
        piper_check("dictionary: replaces known words", string_pos("bˈus", piper_phonemize("car", _us)) > 0);
        piper_dictionary_set("car", "");
        piper_check("dictionary: forget", string_pos("bˈus", piper_phonemize("car", _us)) == 0);
        piper_dictionary_set("car", "bˈus");
        piper_check_eq("dictionary: clear", piper_dictionary_clear(), PiperStatus.Ok);
        piper_check("dictionary: is empty", string_pos("bˈus", piper_phonemize("car", _us)) == 0);
    };

    static check_arguments = function()
    {
        var _none = function(_i) { piper_check("no callback after a refused call", false); };
        piper_check_eq("load: empty path", piper_voice_load("", undefined, _none), PiperStatus.InvalidArgument);
        piper_check("last error has a text", piper_last_error() != "");
        piper_check_eq("load: wrong accent", piper_voice_load("x.onnx", piper_voice_options({ accent: 50 }), _none), PiperStatus.InvalidArgument);
        piper_check_eq("free: no voice", piper_voice_free(12345), PiperStatus.InvalidHandle);
        piper_check_eq("info: no voice", piper_voice_get_info(12345).status, PiperStatus.InvalidHandle);
        piper_check_eq("ready: no voice", piper_voice_is_ready(12345), false);
        piper_check_eq("speak: no voice", piper_speak(12345, "hello", undefined, _none), PiperStatus.InvalidHandle);
        piper_check_eq("utterance: none", piper_utterance_is_valid(12345), false);
        piper_check_eq("utterance: info of none", piper_utterance_get_info(12345).status, PiperStatus.InvalidHandle);
        piper_check_eq("utterance: cancel none", piper_utterance_cancel(12345), PiperStatus.InvalidHandle);
        piper_check_eq("utterance: free none", piper_utterance_free(12345), PiperStatus.InvalidHandle);
        piper_check_eq("utterance: phoneme of none", piper_utterance_get_phoneme(12345, 0).found, false);
        piper_check_eq("utterance: mouth of none", piper_utterance_get_mouth(12345, 0).open, 0);
        var _b = buffer_create(16, buffer_fixed, 1);
        piper_check_eq("utterance: read none", piper_utterance_read(12345, 0, 4, _b, 0), PiperStatus.InvalidHandle);
        piper_check_eq("load_buffer: size", piper_voice_load_buffer(_b, 0, 17, "{}", undefined, _none), PiperStatus.BufferTooSmall);
        buffer_delete(_b);
        piper_check_eq("utterance: wav of none", piper_utterance_save_wav(12345, game_save_id + "x.wav"), PiperStatus.InvalidHandle);
    };

    static start_voices = function()
    {
        for (var _i = 0; _i < array_length(table); _i++)
        {
            var _name = table[_i].name;
            piper_check("load " + _name, load(_name, "piper/" + _name + ".onnx") > 0, piper_last_error());
        }
        piper_check_eq("a voice is not ready at once", piper_voice_is_ready(voices[$ main_voice]), false);
        load("missing", "piper/nobody.onnx");
        load("no config", "piper/" + small + ".onnx", { config_path: "piper/nothing.json" });
        load("not a voice", "piper/notosans-ofl.txt", { config_path: "piper/" + small + ".onnx.json" });
        load("not a config", "piper/" + small + ".onnx", { config_path: "piper/notosans-ofl.txt" });
    };

    static check_voices = function()
    {
        for (var _i = 0; _i < array_length(table); _i++)
        {
            var _t = table[_i], _v = infos[$ _t.name], _n = _t.name + ": ";
            if (!piper_check(_n + "is ready", _v.ready && _v.status == PiperStatus.Ok, _v.error_message)) continue;
            piper_check_eq(_n + "accent", _v.accent, _t.accent);
            piper_check_eq(_n + "speakers", _v.speaker_count, _t.speakers);
            piper_check_eq(_n + "sample rate", _v.sample_rate, _t.rate);
            piper_check_eq(_n + "quality", _v.quality, _t.quality);
            piper_check(_n + "streams and has timings", _v.streams && _v.has_timings);
            piper_check_eq(_n + "get_info says the same", piper_voice_get_info(voices[$ _t.name]).load_ms, _v.load_ms);
            piper_log("info " + _t.name + " loaded in " + string(round(_v.load_ms)) + " ms, language " + _v.language);
        }
        piper_check_eq("missing file", infos[$ "missing"].status, PiperStatus.FileNotFound);
        piper_check("missing file: the text names it", string_pos("nobody.onnx", infos[$ "missing"].error_message) > 0, infos[$ "missing"].error_message);
        piper_check_eq("missing config", infos[$ "no config"].status, PiperStatus.FileNotFound);
        piper_check_eq("not a voice", infos[$ "not a voice"].status, PiperStatus.LoadFailed);
        piper_check_eq("not a config", infos[$ "not a config"].status, PiperStatus.LoadFailed);
        piper_check_eq("speak with a failed voice", piper_speak(voices[$ "missing"], "x", undefined, function(_e) { }), PiperStatus.FileNotFound);
        var _bad = ["missing", "no config", "not a voice", "not a config"];
        for (var _i = 0; _i < 4; _i++) piper_check_eq("free: " + _bad[_i], piper_voice_free(voices[$ _bad[_i]]), PiperStatus.Ok);
        var _vctk = voices[$ "en_GB-vctk-medium"], _who = piper_voice_get_speaker_name(_vctk, 5);
        piper_check("speaker name", string_char_at(_who, 1) == "p" && string_length(_who) == 4, _who);
        piper_check_eq("find speaker", piper_voice_find_speaker(_vctk, _who), 5);
        piper_check_eq("find nobody", piper_voice_find_speaker(_vctk, "bob"), PiperStatus.OutOfRange);
        piper_check_eq("speaker name out of range", piper_voice_get_speaker_name(_vctk, 109), "");
    };

    // Every voice: length, loudness, no clipping, no holes, timings
    static start_speech = function()
    {
        for (var _i = 0; _i < array_length(table); _i++)
        {
            var _t = table[_i];
            var _j = speak(_t.name, voices[$ _t.name], _t.text, { speaker: _t.speaker, seed: 7, rhythm: 0 });
            if (_i == 0)
            {
                piper_check_eq("utterance is valid", piper_utterance_is_valid(_j.utterance), true);
                piper_check_eq("busy: free", piper_utterance_free(_j.utterance), PiperStatus.NotReady);
                piper_check_eq("busy: wav", piper_utterance_save_wav(_j.utterance, game_save_id + "x.wav"), PiperStatus.NotReady);
            }
        }
    };

    static check_speech = function()
    {
        for (var _i = 0; _i < array_length(table); _i++)
        {
            var _t = table[_i], _n = _t.name + ": ", _j = jobs[$ _t.name], _m = measure(_t.name), _u = _j.utterance, _info = piper_utterance_get_info(_u);
            piper_log("info " + _t.name + ": " + string_format(_m.seconds, 1, 3) + " s, rms " + string(round(_m.rms)) + ", peak " + string(_m.peak) + ", jump " + string(_m.jump) + ", quiet " + string(_m.quiet) + ", sha " + string_copy(_m.sha, 1, 10)
                      + ", first audio " + string(round(_info.first_audio_ms)) + " ms, all " + string(round(_info.total_ms)) + " ms (five at once)");
            piper_check(_n + "finished", _j.last == PiperEventType.Finished && _info.state == PiperState.Finished, _j.error);
            piper_check(_n + "one end, nothing after it", _j.ends == 1 && _j.after_end == 0);
            piper_check(_n + "came in pieces, without gaps", _j.events >= 3 && _j.gaps == 0, string(_j.events) + " pieces, " + string(_j.gaps) + " gaps");
            piper_check(_n + "all samples", _j.next == _m.samples && _info.sample_count == _m.samples && _j.total == _m.samples, string(_j.next) + " " + string(_info.sample_count));
            piper_check_near(_n + "length in seconds", _m.seconds, _t.seconds, _t.seconds * 0.03);
            piper_check(_n + "loudness", _m.rms > 1500 && _m.rms < 4500, _m.rms);
            piper_check(_n + "no clipping", _m.peak > 6000 && _m.peak <= 32113, _m.peak);
            piper_check(_n + "no offset", abs(_m.dc) < 60, _m.dc);
            check_joins(_n, _j, _m.jump);
            check_times(_n, _u, _info, _t);
        }
    };

    /// Where two pieces of audio meet, the wave goes on smoothly: no step like a click
    static check_joins = function(_n, _j, _largest)
    {
        var _b = piper_utterance_to_buffer(_j.utterance), _worst = 0;
        if (_b < 0) return;
        for (var _i = 0; _i < array_length(_j.joins); _i++)
        {
            // the step at the join against the steps just before and after it
            var _at = _j.joins[_i], _step = abs(buffer_peek(_b, _at * 2, buffer_s16) - buffer_peek(_b, _at * 2 - 2, buffer_s16)), _near = 0;
            for (var _k = 1; _k <= 60; _k++)
            {
                if (_at + _k + 1 >= _j.next || _at - _k < 1) break;
                _near = max(_near, abs(buffer_peek(_b, (_at + _k) * 2, buffer_s16) - buffer_peek(_b, (_at + _k) * 2 - 2, buffer_s16)), abs(buffer_peek(_b, (_at - _k) * 2, buffer_s16) - buffer_peek(_b, (_at - _k) * 2 - 2, buffer_s16)));
            }
            _worst = max(_worst, _step - _near * 1.5);
        }
        buffer_delete(_b);
        piper_check(_n + "no clicks where the pieces meet", array_length(_j.joins) >= 2 && _worst < 60, _worst);
    };

    static check_times = function(_n, _u, _info, _t)
    {
        piper_check_eq(_n + "sentences", _info.sentence_count, 2);
        piper_check_eq(_n + "words", _info.word_count, 10);
        piper_check(_n + "phonemes", _info.phoneme_count > 35 && _info.phoneme_count < 90, _info.phoneme_count);
        var _before = 0, _order = true, _visemes = {}, _long = 0;
        for (var _i = 0; _i < _info.phoneme_count; _i++)
        {
            var _p = piper_utterance_get_phoneme(_u, _i);
            if (!_p.found || _p.start_time < _before - 0.0001 || _p.end_time < _p.start_time || _p.word < -1 || _p.word >= _info.word_count) _order = false;
            _before = _p.end_time;
            _long = max(_long, _p.end_time - _p.start_time);
            _visemes[$ "v" + string(_p.viseme)] = true;
        }
        piper_check(_n + "phoneme times are in order", _order && _before <= _info.seconds + 0.01, string(_before) + " of " + string(_info.seconds));
        piper_check(_n + "no phoneme is endless", _long < 0.6, _long);
        piper_check(_n + "mouth shapes", variable_struct_names_count(_visemes) >= 7, variable_struct_names_count(_visemes));
        piper_check_eq(_n + "phoneme out of range", piper_utterance_get_phoneme(_u, _info.phoneme_count).found, false);
        // words: their place in the text, their time, and the sound is really there
        var _good = true, _why = "", _b = piper_utterance_to_buffer(_u);
        if (_b < 0) return;
        _before = 0;
        for (var _i = 0; _i < _info.word_count; _i++)
        {
            var _w = piper_utterance_get_word(_u, _i);
            if (!_w.spoken || _w.start_time < _before - 0.0001 || _w.end_time < _w.start_time + 0.03) { _good = false; _why += " time of " + _w.word_text; }
            if (string_copy(_t.text, _w.text_position, _w.text_length) != _w.word_text) { _good = false; _why += " place of " + _w.word_text; }
            if (level(_b, _info.sample_rate, _w.start_time, _w.end_time) < 600) { _good = false; _why += " silence in " + _w.word_text; }
            _before = _w.end_time;
        }
        piper_check(_n + "words have their place, time and sound", _good, _why);
        // no holes: inside each sentence there is always some sound
        var _hole = max(longest_quiet(_b, _info.sample_rate, piper_utterance_get_word(_u, 0).start_time, piper_utterance_get_word(_u, 2).end_time),
                        longest_quiet(_b, _info.sample_rate, piper_utterance_get_word(_u, 3).start_time, piper_utterance_get_word(_u, 9).end_time));
        piper_check(_n + "no holes", _hole < 0.35, string(_hole) + " s of silence");
        // the pause between the sentences is quiet
        var _a = piper_utterance_get_word(_u, 2), _c = piper_utterance_get_word(_u, 3), _mid = _c.start_time - 0.12, _l = level(_b, _info.sample_rate, _mid, _mid + 0.06);
        piper_check(_n + "quiet between the sentences", _mid > _a.end_time && _l < 150, string(_a.end_time) + " " + string(_c.start_time) + " " + string(_l));
        buffer_delete(_b);
        // the mouth
        var _closed = 1, _open = 0, _range = true;
        for (var _i = 0; _i < _info.phoneme_count; _i++)
        {
            var _p = piper_utterance_get_phoneme(_u, _i), _m = piper_utterance_get_mouth(_u, (_p.start_time + _p.end_time) / 2);
            if (_p.viseme == PiperViseme.Closed) _closed = min(_closed, _m.open);
            if (_p.viseme == PiperViseme.Open) _open = max(_open, _m.open);
            if (_m.open < 0 || _m.open > 1 || _m.wide < 0 || _m.wide > 1 || _m.round < 0 || _m.round > 1 || _m.loudness < 0 || _m.loudness > 1) _range = false;
            if (_p.end_time - _p.start_time > 0.01 && _m.phoneme != _i) _range = false;
        }
        piper_check(_n + "mouth: shut for p b m, open for a", _closed < 0.12 && _open > 0.5, string(_closed) + " " + string(_open));
        piper_check(_n + "mouth: numbers in range", _range);
        piper_check(_n + "mouth: at rest after the end", piper_utterance_get_mouth(_u, _info.seconds + 1).open == 0 && piper_utterance_get_mouth(_u, -1).phoneme == -1);
    };

    static level = function(_b, _rate, _from, _to)
    {
        var _i0 = max(0, floor(_from * _rate)), _i1 = min(floor(_to * _rate), buffer_get_size(_b) div 2), _sum = 0;
        for (var _i = _i0; _i < _i1; _i++) _sum += sqr(buffer_peek(_b, _i * 2, buffer_s16));
        return _i1 > _i0 ? sqrt(_sum / (_i1 - _i0)) : 0;
    };

    /// Seconds of the longest quiet stretch in a part
    static longest_quiet = function(_b, _rate, _from, _to)
    {
        var _best = 0, _run = 0;
        for (var _t = _from; _t < _to; _t += 0.02)
        {
            _run = level(_b, _rate, _t, _t + 0.02) < 100 ? _run + 0.02 : 0;
            _best = max(_best, _run);
        }
        return _best;
    };

    static start_options = function()
    {
        var _v = voices[$ main_voice], _t = "The river runs to the sea.", _vctk = voices[$ "en_GB-vctk-medium"];
        speak("seed 11", _v, _t, { seed: 11 });
        speak("seed 11 again", _v, _t, { seed: 11 });
        speak("seed 12", _v, _t, { seed: 12 });
        speak("no seed", _v, _t);
        speak("no seed again", _v, _t);
        speak("flat 1", _v, _t, { expressiveness: 0, rhythm: 0, seed: 1 });
        speak("flat 2", _v, _t, { expressiveness: 0, rhythm: 0, seed: 2 });
        speak("fast", _v, _t, { rhythm: 0, speed: 2, seed: 1 });
        speak("slow", _v, _t, { rhythm: 0, speed: 0.5, seed: 1 });
        speak("quiet", _v, _t, { volume: 0.25, seed: 11 });
        speak("loud", _v, _t, { volume: 4, seed: 11 });
        speak("silent", _v, _t, { volume: 0, seed: 11 });
        speak("pause", _v, "The river runs [[pause 1]] to the sea.", { seed: 11 });
        speak("phonemes", _v, piper_phonemize(_t, PiperAccent.EnglishUS), { seed: 11, phonemes: true });
        speak("inside", _v, "The river runs to the [[sˈiː]].", { seed: 11 });
        speak("speaker 5", _vctk, _t, { speaker: 5, seed: 11 });
        speak("speaker 12", _vctk, _t, { speaker: 12, seed: 11 });
        speak("long", voices[$ small], string_repeat("Uno, dos y tres. ", 12), { sentence_pause: 0.5, seed: 3, rhythm: 0 });
        speak("short pause", voices[$ small], string_repeat("Uno, dos y tres. ", 12), { sentence_pause: 0, seed: 3, rhythm: 0 });
        var _none = function(_e) { piper_check("no callback after a refused speak", false); };
        piper_check_eq("speed 0", piper_speak(_v, _t, piper_speak_options({ speed: 0 }), _none), PiperStatus.InvalidArgument);
        piper_check_eq("expressiveness 9", piper_speak(_v, _t, piper_speak_options({ expressiveness: 9 }), _none), PiperStatus.InvalidArgument);
        piper_check_eq("volume -1", piper_speak(_v, _t, piper_speak_options({ volume: -1 }), _none), PiperStatus.InvalidArgument);
        piper_check_eq("speaker 1 of 1", piper_speak(_v, _t, piper_speak_options({ speaker: 1 }), _none), PiperStatus.OutOfRange);
        piper_check_eq("speaker -1", piper_speak(_v, _t, piper_speak_options({ speaker: -1 }), _none), PiperStatus.OutOfRange);
    };

    static check_options = function()
    {
        var _m = {}, _names = ["seed 11", "seed 11 again", "seed 12", "no seed", "no seed again", "flat 1", "flat 2", "fast", "slow", "quiet", "loud", "silent", "pause", "phonemes", "inside", "speaker 5", "speaker 12", "long", "short pause"];
        for (var _i = 0; _i < array_length(_names); _i++)
        {
            _m[$ _names[_i]] = measure(_names[_i]);
            piper_check("option " + _names[_i] + ": finished", jobs[$ _names[_i]].last == PiperEventType.Finished, jobs[$ _names[_i]].error);
        }
        var _a = _m[$ "seed 11"];
        piper_check_eq("the same seed, the same speech", _m[$ "seed 11 again"].sha, _a.sha);
        piper_check("another seed, other speech", _m[$ "seed 12"].sha != _a.sha);
        piper_check("no seed, always other speech", _m[$ "no seed"].sha != _m[$ "no seed again"].sha);
        piper_check_eq("the seed that was used", piper_utterance_get_info(jobs[$ "seed 11"].utterance).seed, 11);
        piper_check("a seed was chosen", piper_utterance_get_info(jobs[$ "no seed"].utterance).seed > 0);
        piper_check_eq("expressiveness 0 and rhythm 0: no chance left", _m[$ "flat 1"].sha, _m[$ "flat 2"].sha);
        var _normal = _m[$ "flat 1"].seconds;
        piper_check_near("twice as fast", _m[$ "fast"].seconds / _normal, 0.5, 0.06);
        piper_check_near("half as fast", _m[$ "slow"].seconds / _normal, 2, 0.12);
        piper_check_near("volume 0.25", _m[$ "quiet"].rms / max(1, _a.rms), 0.25, 0.02);
        piper_check("volume 4 does not clip", _m[$ "loud"].peak <= 32113 && _m[$ "loud"].rms > _a.rms * 2, string(_m[$ "loud"].peak) + " " + string(_m[$ "loud"].rms));
        piper_check_eq("volume 0", _m[$ "silent"].peak, 0);
        piper_check("a pause of one second", _m[$ "pause"].quiet > 0.95 && _m[$ "pause"].quiet < 1.6, _m[$ "pause"].quiet);
        piper_check_eq("phonemes say the same as the text", _m[$ "phonemes"].sha, _a.sha);
        piper_check_eq("phonemes inside the text", _m[$ "inside"].sha, _a.sha);
        piper_check("speakers differ", _m[$ "speaker 5"].sha != _m[$ "speaker 12"].sha);
        piper_check_near("sentence_pause", _m[$ "long"].seconds - _m[$ "short pause"].seconds, 11 * 0.5, 0.01);
        var _l = piper_utterance_get_info(jobs[$ "long"].utterance);
        piper_check("a long text: 12 sentences, 48 words", _l.sentence_count == 12 && _l.sentences_done == 12 && _l.word_count == 48, string(_l.sentence_count) + " " + string(_l.word_count));

        // reading parts
        var _u = jobs[$ "seed 11"].utterance, _n = _a.samples, _whole = piper_utterance_to_buffer(_u), _part = buffer_create(2048, buffer_fixed, 1);
        buffer_fill(_part, 0, buffer_u8, 0, 2048);
        piper_check_eq("read: a part", piper_utterance_read(_u, 5000, 500, _part, 24), 500);
        var _same = _whole >= 0;
        for (var _i = 0; _i < 500 && _same; _i++)
            if (buffer_peek(_part, 24 + _i * 2, buffer_s16) != buffer_peek(_whole, 10000 + _i * 2, buffer_s16)) _same = false;
        piper_check("read: the right part, nothing beside it", _same && buffer_peek(_part, 22, buffer_s16) == 0 && buffer_peek(_part, 1024, buffer_s16) == 0);
        piper_check_eq("read: the end is shorter", piper_utterance_read(_u, _n - 10, 500, _part, 0), 10);
        piper_check_eq("read: after the end", piper_utterance_read(_u, _n + 1, 1, _part, 0), PiperStatus.OutOfRange);
        piper_check_eq("read: buffer too small", piper_utterance_read(_u, 0, 1025, _part, 0), PiperStatus.BufferTooSmall);
        piper_check_eq("read: negative", piper_utterance_read(_u, -1, 5, _part, 0), PiperStatus.InvalidArgument);
        buffer_delete(_part);
        if (_whole >= 0) buffer_delete(_whole);

        // the .wav file
        if (os_browser == browser_not_a_browser)
        {
            var _f = game_save_id + "gmpiper_autotest_speech.wav";
            if (piper_check("wav: written", piper_utterance_save_wav(_u, _f) == PiperStatus.Ok, piper_last_error()))
            {
                var _w = buffer_load(_f);
                piper_check_eq("wav: size", buffer_get_size(_w), 44 + _n * 2);
                piper_check("wav: header", buffer_peek(_w, 0, buffer_u32) == 0x46464952 && buffer_peek(_w, 8, buffer_u32) == 0x45564157 && buffer_peek(_w, 4, buffer_u32) == 36 + _n * 2
                            && buffer_peek(_w, 22, buffer_u16) == 1 && buffer_peek(_w, 24, buffer_u32) == 22050 && buffer_peek(_w, 34, buffer_u16) == 16 && buffer_peek(_w, 40, buffer_u32) == _n * 2);
                piper_check_eq("wav: the same samples", buffer_sha1(_w, 44, _n * 2), _a.sha);
                buffer_delete(_w);
            }
            piper_check_eq("wav: a folder that isn't there", piper_utterance_save_wav(_u, game_save_id + "no/such/folder/x.wav"), PiperStatus.WriteFailed);
        }
        for (var _i = 0; _i < array_length(_names); _i++) piper_utterance_free(jobs[$ _names[_i]].utterance);
        piper_check("freed", !piper_utterance_is_valid(_u));
    };

    static start_cancel = function()
    {
        var _v = voices[$ main_voice], _long = string_repeat("This sentence will never be finished, because somebody stops it. ", 20);
        speak("empty", _v, "");
        speak("only signs", _v, "... !? -- ");
        speak("cancelled at once", _v, _long);
        piper_utterance_cancel(jobs[$ "cancelled at once"].utterance);
        speak("in the middle", _v, _long);
        speak("cancelled later", _v, _long);
        speak("after that", _v, "Still here.");
    };

    static update_cancel = function()
    {
        if (jobs[$ "in the middle"].events > 0) piper_utterance_cancel(jobs[$ "in the middle"].utterance);
        if (jobs[$ "cancelled later"].events > 2) piper_utterance_cancel(jobs[$ "cancelled later"].utterance);
        return waiting == 0;
    };

    static check_cancel = function()
    {
        piper_check("empty text", jobs[$ "empty"].last == PiperEventType.Failed && jobs[$ "empty"].status == PiperStatus.NoPhonemes, string(jobs[$ "empty"].last) + " " + string(jobs[$ "empty"].status));
        piper_check_eq("signs only", jobs[$ "only signs"].status, PiperStatus.NoPhonemes);
        var _names = ["cancelled at once", "cancelled later", "in the middle"];
        for (var _i = 0; _i < 3; _i++)
        {
            var _j = jobs[$ _names[_i]], _s = piper_utterance_get_info(_j.utterance);
            piper_check(_names[_i], _j.last == PiperEventType.Cancelled && _s.state == PiperState.Cancelled && _j.ends == 1 && _j.after_end == 0 && _s.sentences_done < 20, string(_j.last) + " " + string(_s.sentences_done));
            piper_check_eq(_names[_i] + ": cancel again", piper_utterance_cancel(_j.utterance), PiperStatus.Ok);
            piper_check_eq(_names[_i] + ": free", piper_utterance_free(_j.utterance), PiperStatus.Ok);
        }
        piper_check_eq("the next one is said", jobs[$ "after that"].last, PiperEventType.Finished);
    };

    // A voice from a buffer; a voice that is freed while it speaks
    static start_memory = function()
    {
        var _v = -1;
        if (os_browser == browser_not_a_browser)
        {
            var _m = buffer_load("piper/" + small + ".onnx"), _c = buffer_load("piper/" + small + ".onnx.json");
            var _json = buffer_read(_c, buffer_text);
            waiting++;
            _v = piper_voice_load_buffer(_m, 0, buffer_get_size(_m), _json, piper_voice_options({ threads: 1, accent: PiperAccent.SpanishLA }), method(self, function(_i)
            {
                waiting--;
                infos[$ "memory"] = _i;
            }));
            buffer_delete(_m);  // it was copied
            buffer_delete(_c);
        }
        else _v = load("memory", "piper/" + small + ".onnx", { accent: PiperAccent.SpanishLA });  // a browser has no buffer_load
        piper_check("load_buffer", _v > 0, piper_last_error());
        voices[$ "memory"] = _v;
        // it is still loading: the text waits
        speak("memory", _v, "Hola, zapato.", { seed: 4 });
        // this one loses its voice
        load("lost", "piper/" + small + ".onnx", { threads: 1 });
        speak("lost", voices[$ "lost"], string_repeat("Una frase muy larga que nadie va a terminar. ", 20));
    };

    static update_memory = function()
    {
        if (jobs[$ "lost"].events > 1 && piper_voice_is_ready(voices[$ "lost"])) piper_voice_free(voices[$ "lost"]);
        return waiting == 0;
    };

    static check_memory = function()
    {
        var _i = infos[$ "memory"];
        piper_check("a voice from a buffer", _i.ready && _i.accent == PiperAccent.SpanishLA, _i.error_message);
        piper_check("it speaks", jobs[$ "memory"].last == PiperEventType.Finished && jobs[$ "memory"].total > 8000, jobs[$ "memory"].error);
        piper_check_eq("an utterance outlives its voice", piper_voice_free(voices[$ "memory"]), PiperStatus.Ok);
        piper_check_eq("and can be read", piper_utterance_get_info(jobs[$ "memory"].utterance).sample_count, jobs[$ "memory"].total);
        piper_check_eq("a freed voice stops speaking", jobs[$ "lost"].last, PiperEventType.Cancelled);
        piper_check("frames go on while speech is made", count_frames > 60, count_frames);
        piper_log("info frames while speech was made: average " + string(sum_frames / max(1, count_frames)) + " ms, longest " + string(slowest) + " ms");
    };

    // PiperSpeaker plays a text in real time
    static start_player = function()
    {
        player = new PiperSpeaker(voices[$ main_voice], { seed: 21 });
        player_data = { ended: 0, moved: 0, words: 0, sound: 0, word: -1, back: 0, time: 0 };
        player.on_end = method(player_data, function(_finished) { ended += _finished ? 1 : 100; });
        player.gain = 0.5;
        piper_check("speaker: say", player.say("First this is said.") > 0, player.error_message);
        piper_check("speaker: is talking", player.is_talking());
        piper_check("speaker: say something else", player.say("My mother baked a warm apple pie.") > 0, player.error_message);
        piper_check_eq("speaker: the first was stopped", player_data.ended, 100);
        player_data.ended = 0;
        started = current_time;
    };

    static update_player = function()
    {
        var _d = player_data;
        player.update();
        if (player.time < _d.time && player.is_talking()) _d.back++;
        _d.time = player.time;
        if (player.mouth.open > 0.4) _d.moved++;
        if (player.__sound >= 0 && audio_is_playing(player.__sound)) _d.sound++;
        if (player.word != _d.word)
        {
            _d.word = player.word;
            _d.words++;
        }
        if (player.is_talking() && current_time - started < 60000) return false;
        var _seconds = piper_utterance_get_info(player.utterance).seconds;
        piper_check_eq("speaker: ended once", _d.ended, 1);
        piper_check("speaker: the sound played", _d.sound > 5, _d.sound);
        piper_check("speaker: the mouth moved", _d.moved > 2, _d.moved);
        // one word less when a single frame took longer than a short word
        piper_check("speaker: every word was seen", _d.words == 7 || (_d.words >= 5 && _d.word == 6 && slowest > 80), string(_d.words) + " of 7");
        piper_check_near("speaker: heard to the end", _d.time, _seconds, 0.1);
        piper_check_eq("speaker: time never went back", _d.back, 0);
        // a computer that makes speech slower than it is heard has to wait in between: that much later is right
        var _wall = (current_time - started) / 1000, _made = piper_utterance_get_info(player.utterance).total_ms / 1000;
        piper_check("speaker: in real time", _wall > _seconds - 0.3 && _wall < _seconds + _made + 1, string(_wall) + " s for " + string(_seconds) + " s, made in " + string(_made) + " s");
        var _u = player.utterance;
        player.destroy();
        piper_check("speaker: destroy frees the utterance", !piper_utterance_is_valid(_u));
        return true;
    };

    // How fast one voice is when nothing else is going on; then everything goes
    static start_end = function()
    {
        speak("speed test", voices[$ main_voice], "When the sunlight strikes raindrops in the air, they act as a prism and form a rainbow.", { seed: 1 });
    };

    static check_end = function()
    {
        var _i = piper_utterance_get_info(jobs[$ "speed test"].utterance);
        // a number, not a check: it depends on the device and on what else it is doing
        if (_i.seconds * 1000 < _i.total_ms) piper_log("info SLOWER THAN IT IS HEARD: this device is too slow, or busy");
        piper_log("info speed (" + main_voice + "): " + string_format(_i.seconds, 1, 2) + " s of speech in " + string(round(_i.total_ms)) + " ms, " + string_format(_i.seconds * 1000 / max(1, _i.total_ms), 1, 1)
                  + " x real time, first audio after " + string(round(_i.first_audio_ms)) + " ms");
        piper_cancel_all();
        for (var _k = 0; _k < array_length(table); _k++) piper_check_eq("free " + table[_k].name, piper_voice_free(voices[$ table[_k].name]), PiperStatus.Ok);
        var _names = variable_struct_get_names(jobs);
        for (var _k = 0; _k < array_length(_names); _k++)
            if (piper_utterance_is_valid(jobs[$ _names[_k]].utterance)) piper_utterance_free(jobs[$ _names[_k]].utterance);
        piper_check_eq("shutdown", piper_shutdown(), PiperStatus.Ok);
        piper_check("all gone", !piper_utterance_is_valid(jobs[$ "speed test"].utterance) && !piper_voice_is_ready(voices[$ main_voice]));
    };
}
