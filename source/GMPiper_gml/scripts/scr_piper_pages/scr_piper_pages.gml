// GMPiper demo: the pages of the menu. A page is a struct with update(), draw() and destroy().

function piper_pages_init()
{
    global.piper_pages = [
        { title: "The treasure map", info: "A captain and his parrot act a short scene. Every voice is made while it plays", make: function() { return new PiperPageShip(); } },
        { title: "A conversation", info: "Three characters talk with each other; their mouths follow the sounds", make: function() { return new PiperPageTalk(); } },
        { title: "Say anything", info: "Type a text, choose a voice, change speed and expression; see the phonemes and their times", make: function() { return new PiperPageType(); } },
        { title: "A crowd", info: "One voice file with 109 speakers. Touch the characters: several can talk at once", make: function() { return new PiperPageCrowd(); } },
    ];
}

function piper_looks()
{
    return [
        { skin: make_colour_rgb(236, 188, 150), hair: make_colour_rgb(92, 58, 40), shirt: make_colour_rgb(70, 120, 190), style: 0 },
        { skin: make_colour_rgb(198, 140, 102), hair: make_colour_rgb(66, 48, 56), shirt: make_colour_rgb(190, 80, 96), style: 1 },
        { skin: make_colour_rgb(240, 200, 170), hair: make_colour_rgb(176, 176, 184), shirt: make_colour_rgb(86, 140, 96), style: 2 },
        { skin: make_colour_rgb(134, 90, 66), hair: make_colour_rgb(62, 48, 56), shirt: make_colour_rgb(224, 160, 60), style: 3 },
        { skin: make_colour_rgb(250, 214, 186), hair: make_colour_rgb(206, 120, 52), shirt: make_colour_rgb(120, 92, 180), style: 1 },
        { skin: make_colour_rgb(160, 110, 80), hair: make_colour_rgb(72, 50, 40), shirt: make_colour_rgb(60, 150, 150), style: 0 },
    ];
}

// ---------------------------------------------------------------------------------------------------------------------
// A conversation
// ---------------------------------------------------------------------------------------------------------------------

function PiperPageTalk() constructor
{
    var _looks = piper_looks();
    cast = [
        { name: "Joe", speaker: new PiperSpeaker(piper_demo_voice("en_US-joe-medium")), face: new PiperFace(_looks[0]) },
        { name: "Kristin", speaker: new PiperSpeaker(piper_demo_voice("en_US-kristin-medium")), face: new PiperFace(_looks[1]) },
        { name: "David", speaker: new PiperSpeaker(piper_demo_voice("es_ES-davefx-medium")), face: new PiperFace(_looks[2]) },
    ];
    lines = [
        { who: 0, text: "Good evening! Did you two see the lights over the harbour last night?" },
        { who: 1, text: "I did. Seven of them, green and gold, and not a sound. It gave me goosebumps." },
        { who: 2, text: "¡Yo también las vi! Pensé que eran fuegos artificiales, pero no hacían ruido." },
        { who: 0, text: "Fireworks without a bang? Then we should ask the old lighthouse keeper." },
        { who: 1, text: "Great idea. But this time, you knock on the door!" },
    ];
    line = -1;
    wait = 0.4;
    shot = false;
    heard = 0;

    static update = function()
    {
        var _busy = line >= 0 && cast[lines[line].who].speaker.is_talking();
        for (var _i = 0; _i < array_length(cast); _i++)
        {
            cast[_i].speaker.update();
            cast[_i].face.update(cast[_i].speaker.mouth);
        }
        if (line >= 0) heard = max(heard, cast[lines[line].who].speaker.time);
        if (global.piper_autotest)
        {
            // the picture: in the middle of a vowel of the second line
            var _m = cast[1].speaker.mouth;
            if (line == 1 && !shot && cast[1].speaker.time > 1 && _m.open > 0.5)
            {
                shot = true;
                piper_screenshot("talk");
            }
            if (line == 2 && cast[2].speaker.time > 0.5)
            {
                piper_check("page: a conversation", shot, "no open mouth was seen");
                piper_autotest_next();
                return;
            }
        }
        if (_busy) return;
        wait -= delta_time / 1000000;
        if (wait > 0) return;
        wait = 0.35;
        line = (line + 1) mod array_length(lines);
        cast[lines[line].who].speaker.say(lines[line].text);
    };

    static draw = function()
    {
        draw_rectangle_colour(0, 0, 1280, 470, make_colour_rgb(26, 32, 58), make_colour_rgb(26, 32, 58), make_colour_rgb(74, 66, 104), make_colour_rgb(74, 66, 104), false);
        for (var _i = 0; _i < array_length(cast); _i++)
        {
            var _x = 250 + _i * 390;
            cast[_i].face.draw(_x, 250, 120);
        }
        draw_set_colour(make_colour_rgb(24, 26, 32));
        draw_rectangle(0, 470, 1280, 720, false);
        draw_set_halign(fa_center);
        for (var _i = 0; _i < array_length(cast); _i++) piper_text(250 + _i * 390, 482, cast[_i].name, line >= 0 && lines[line].who == _i ? c_yellow : c_ltgray);
        draw_set_halign(fa_left);
        if (line < 0) return;
        var _s = cast[lines[line].who].speaker;
        draw_set_font(global.piper_font_big);
        piper_draw_subtitles(140, 540, 1000, lines[line].text, _s);
        draw_set_font(global.piper_font);
        if (_s.error_message != "") piper_text(140, 660, _s.error_message, c_yellow);
        else if (_s.is_talking() && _s.time == 0) piper_text(140, 660, "loading the voice ...", c_gray);
    };

    static destroy = function()
    {
        for (var _i = 0; _i < array_length(cast); _i++) cast[_i].speaker.destroy();
    };
}

// ---------------------------------------------------------------------------------------------------------------------
// Say anything
// ---------------------------------------------------------------------------------------------------------------------

function PiperPageType() constructor
{
    choices = [
        { label: "Joe (US)", file: "en_US-joe-medium", text: "Doctor Smith paid $3.50 for 12 apples at 7:45, and he was rather pleased!" },
        { label: "Kristin (US)", file: "en_US-kristin-medium", text: "The quick brown fox jumps over the lazy dog. Really? Yes, really." },
        { label: "VCTK (UK)", file: "en_GB-vctk-medium", text: "Please call Stella, and ask her to bring these things from the shop." },
        { label: "David (ES)", file: "es_ES-davefx-medium", text: "El 21 de marzo, a las 8:30, la cigüeña volvió al campanario." },
        { label: "Carl, small (ES)", file: "es_ES-carlfm-x_low", text: "El murciélago feliz comía cardillo y kiwi mientras tocaba el saxofón." },
    ];
    choice = 0;
    text = choices[0].text;
    speed = 1;
    expressiveness = 1;
    rhythm = 1;
    speaker = new PiperSpeaker(piper_demo_voice(choices[0].file));
    face = new PiperFace(piper_looks()[3]);
    keyboard_string = text;
    time = 0;
    tested = 0;
    saved = "";

    static speak = function()
    {
        speaker.say(text, { speed: speed, expressiveness: expressiveness, rhythm: rhythm });
        saved = "";
    };

    static pick_voice = function(_i)
    {
        speaker.destroy();
        choice = _i;
        text = choices[_i].text;
        keyboard_string = text;
        speaker = new PiperSpeaker(piper_demo_voice(choices[_i].file));
        speak();
    };

    static update = function()
    {
        time += delta_time / 1000000;
        if (!global.piper_autotest) text = string_replace_all(keyboard_string, "\n", " ");
        if (keyboard_check_pressed(vk_enter)) speak();
        speaker.update();
        face.update(speaker.mouth);
        if (!global.piper_autotest) return;
        if (tested == 0)
        {
            tested = 1;
            speak();
        }
        if (tested == 1 && speaker.time > 1.2 && speaker.mouth.open > 0.35)
        {
            tested = 2;
            piper_screenshot("type");
        }
        if (tested == 2 || time > 240)
        {
            piper_check("page: say anything", tested == 2, speaker.error_message);
            piper_autotest_next();
        }
    };

    static draw = function()
    {
        piper_text(40, 18, "Type a text and press Enter. [[pause 0.5]] is a pause.", c_ltgray);
        draw_set_colour(make_colour_rgb(38, 42, 52));
        draw_roundrect_ext(40, 60, 860, 190, 12, 12, false);
        draw_set_font(global.piper_font_big);
        piper_draw_subtitles(60, 74, 780, text + (current_time mod 1000 < 500 ? "_" : ""), speaker);
        draw_set_font(global.piper_font);
        if (piper_button(40, 206, 160, 44, "Speak")) speak();
        if (piper_button(212, 206, 160, 44, "Stop")) speaker.stop();
        if (piper_button(384, 206, 200, 44, "Save as WAV") && speaker.utterance > 0)
        {
            var _f = game_save_id + "speech.wav";
            saved = piper_utterance_save_wav(speaker.utterance, _f) == PiperStatus.Ok ? "saved: " + _f : piper_last_error();
        }
        if (saved != "") piper_text(600, 216, string_copy(saved, 1, 60), c_ltgray);
        for (var _i = 0; _i < array_length(choices); _i++)
            if (piper_button(40 + _i * 165, 270, 155, 40, choices[_i].label, _i == choice)) pick_voice(_i);
        speed = piper_slider(40, 330, 240, "speed", speed, 0.5, 2);
        expressiveness = piper_slider(320, 330, 240, "expressiveness", expressiveness, 0, 2);
        rhythm = piper_slider(600, 330, 240, "rhythm", rhythm, 0, 2);
        face.draw(1070, 250, 120);

        // the sound of the last 4 seconds around now, with the phonemes
        draw_set_colour(make_colour_rgb(32, 36, 44));
        draw_rectangle(40, 480, 1240, 690, false);
        if (speaker.error_message != "") piper_text(60, 500, speaker.error_message, c_yellow);
        if (speaker.utterance <= 0) return;
        var _info = piper_utterance_get_info(speaker.utterance), _span = 2.4, _from = max(0, speaker.time - _span / 2), _mid = 610;
        var _sx = 1200 / _span;
        // phonemes
        var _shown = 0;
        for (var _i = 0; _i < _info.phoneme_count; _i++)
        {
            var _p = piper_utterance_get_phoneme(speaker.utterance, _i);
            if (_p.end_time < _from) continue;
            if (_p.start_time > _from + _span) break;
            var _x0 = max(40, 40 + (_p.start_time - _from) * _sx), _x1 = min(1240, 40 + (_p.end_time - _from) * _sx);
            var _now = speaker.mouth.phoneme == _i;
            draw_set_colour(_now ? make_colour_rgb(60, 120, 200) : (_i mod 2 == 0 ? make_colour_rgb(46, 52, 64) : make_colour_rgb(38, 43, 53)));
            draw_rectangle(_x0, 480, _x1, 520, false);
            if (_x1 - _x0 > 10)
            {
                draw_set_halign(fa_center);
                piper_text((_x0 + _x1) / 2, 486, _p.symbol, c_white);
                draw_set_halign(fa_left);
            }
            _shown++;
        }
        // the wave, from the same samples that are played
        var _rate = _info.sample_rate, _first = floor(_from * _rate), _n = min(floor(_span * _rate), _info.sample_count - _first);
        if (_n > 600)
        {
            var _b = buffer_create(_n * 2, buffer_fixed, 2);
            piper_utterance_read(speaker.utterance, _first, _n, _b, 0);
            draw_set_colour(make_colour_rgb(110, 190, 250));
            draw_primitive_begin(pr_linelist);
            for (var _k = 0; _k < 600; _k++)
            {
                var _at = floor(_k * _span * _rate / 600);
                if (_at + 24 >= _n) break;
                var _hi = 0;
                for (var _j = 0; _j < 24; _j += 4) _hi = max(_hi, abs(buffer_peek(_b, (_at + _j) * 2, buffer_s16)));
                var _h = _hi / 32768 * 85;
                draw_vertex(40 + _k * 2, _mid - _h);
                draw_vertex(40 + _k * 2, _mid + _h + 1);
            }
            draw_primitive_end();
            buffer_delete(_b);
        }
        draw_set_colour(c_yellow);
        draw_line(40 + (speaker.time - _from) * _sx, 480, 40 + (speaker.time - _from) * _sx, 690);
        piper_text(40, 694, "first sound after " + string(round(_info.first_audio_ms)) + " ms, " + string_format(_info.seconds, 1, 2) + " s of speech made in " + string(round(_info.total_ms)) + " ms, seed " + string(_info.seed), c_gray);
        if (_info.state == PiperState.Waiting) piper_text(60, 560, "loading the voice ...", c_gray);
    };

    static destroy = function() { speaker.destroy(); };
}

// ---------------------------------------------------------------------------------------------------------------------
// A crowd
// ---------------------------------------------------------------------------------------------------------------------

function PiperPageCrowd() constructor
{
    voice = piper_demo_voice("en_GB-vctk-medium");
    people = [];
    lines = ["Fresh bread! Two for the price of one!", "Have you seen my goat? She is wearing a hat.", "The king is coming to town tomorrow.", "Mind the puddle, dear.",
             "I used to be an adventurer, you know.", "Is it raining, or is it just me?", "Best swords in the valley, ask anyone!", "Shh! The walls have ears."];
    var _looks = piper_looks(), _numbers = [0, 5, 12, 22, 31, 44, 60, 77];
    for (var _i = 0; _i < 8; _i++)
        array_push(people, { number: _numbers[_i], heard: false, speaker: new PiperSpeaker(voice, { speaker: _numbers[_i] }), face: new PiperFace(_looks[(_i * 5 + (_i div 4)) mod 6]), text: lines[_i] });
    time = 0;
    started = false;
    shot = false;
    most = 0;

    static update = function()
    {
        time += delta_time / 1000000;
        var _n = 0;
        for (var _i = 0; _i < 8; _i++)
        {
            var _p = people[_i];
            _p.speaker.update();
            _p.face.update(_p.speaker.mouth);
            if (_p.speaker.is_talking() && _p.speaker.time > 0) _n++;
        }
        most = max(most, _n);
        if (!global.piper_autotest) return;
        if (!started)
        {
            started = true;
            for (var _i = 0; _i < 4; _i++) people[_i * 2].speaker.say(people[_i * 2].text);
        }
        // speech is made one sentence after another: how many overlap depends on how fast the computer is
        for (var _i = 0; _i < 8; _i++) if (people[_i].speaker.time > 0) people[_i].heard = true;
        var _heard = 0;
        for (var _i = 0; _i < 8; _i++) _heard += people[_i].heard;
        if (_n >= 2 && !shot)
        {
            shot = true;
            piper_screenshot("crowd");
        }
        if ((_heard >= 4 && shot) || time > 300)
        {
            piper_check("page: four of a crowd talk, some at once", _heard == 4 && most >= 2, string(_heard) + " heard, " + string(most) + " at once");
            piper_autotest_next();
        }
    };

    static draw = function()
    {
        piper_text(40, 18, "Touch a character. Everybody here uses the same voice file.", c_ltgray);
        for (var _i = 0; _i < 8; _i++)
        {
            var _p = people[_i], _x = 170 + (_i mod 4) * 313, _y = 190 + (_i div 4) * 330;
            _p.face.draw(_x, _y, 68);
            draw_set_colour(make_colour_rgb(24, 26, 32));
            draw_rectangle(_x - 150, _y + 120, _x + 150, _y + 200, false);
            draw_set_halign(fa_center);
            piper_text(_x, _y + 122, "speaker " + string(_p.number), c_gray);
            draw_set_colour(c_white);
            if (_p.speaker.is_talking()) draw_text_ext(_x, _y + 146, _p.text, 22, 290);
            draw_set_halign(fa_left);
            if (!global.piper_autotest && mouse_check_button_pressed(mb_left) && point_in_rectangle(device_mouse_x_to_gui(0), device_mouse_y_to_gui(0), _x - 110, _y - 110, _x + 110, _y + 130))
                _p.speaker.say(_p.text);
        }
        var _i = piper_voice_get_info(voice);
        if (!_i.ready) piper_text(900, 18, _i.status == PiperStatus.NotReady ? "loading the voice ..." : _i.error_message, c_yellow);
    };

    static destroy = function()
    {
        for (var _i = 0; _i < 8; _i++) people[_i].speaker.destroy();
    };
}
