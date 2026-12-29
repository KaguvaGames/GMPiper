// The page "The treasure map": a captain and his parrot act a short scene. Nothing was recorded: GMPiper makes the voices from the text
// while the scene runs, and the lips and the beak follow piper_utterance_get_mouth. The picture is made by the shader shd_piper_ship.

/// The widest picture that this graphics card draws in less than 26 ms
function piper_best_width(_sizes, _draw)
{
    surface_getpixel(_draw(320), 2, 2);             // the first picture also makes the shader ready
    var _t0 = get_timer(), _s = -1;
    repeat (4) _s = _draw(480);
    surface_getpixel(_s, 2, 2);
    var _ms = (get_timer() - _t0) / 4000, _best = _sizes[0];
    for (var _i = 1; _i < array_length(_sizes); _i++) if (_ms * sqr(_sizes[_i] / 480) < 26) _best = _sizes[_i];
    return _best;
}

function PiperPageShip() constructor
{
    // who: 0 the captain, 1 the parrot. shot: the camera. wing: the parrot points
    lines = [
        { who: 0, text: "Read me the map again, Polly. Where is the treasure?", shot: 0 },
        { who: 1, text: "Under a palm tree, captain. It says so right here.", shot: 2, wing: true },
        { who: 0, text: "Under a palm tree? There are four hundred palm trees on that island!", shot: 1 },
        { who: 1, text: "Then you had better start digging.", shot: 2 },
        { who: 0, text: "And what will you do?", shot: 1 },
        { who: 1, text: "I will supervise.", shot: 0, wing: true }];
    // eye, what it looks at, how near
    shots = [
        [[0.05, 0.25, 7.2], [0.02, -0.35, 0], 2.05],
        [[0.10, 0.10, 5.2], [-1.05, -0.12, 0], 2.15],
        [[0.45, 0.25, 5.0], [1.25, -0.38, 0], 2.15]];
    options = [{ speed: 0.95, volume: 1, seed: 5 }, { speed: 1.05, volume: 1, seed: 3 }];
    cast = [new PiperSpeaker(piper_demo_voice("en_US-joe-medium"), options[0]), new PiperSpeaker(piper_demo_voice("en_US-kristin-medium"), options[1])];
    mouths = [{ open: 0, wide: 0, round_: 0, loud: 0 }, { open: 0, wide: 0, round_: 0, loud: 0 }];
    line = -1;
    wait = 0.8;
    clock = 0;
    wing = 0;
    turned = 0;                     // who looks at whom
    eye = [0.05, 0.25, 7.2];
    at = [0.02, -0.35, 0];
    near = 2.05;
    canvas = -1;
    wide = 0;
    shot = false;
    film = global.piper_show;
    made = [];                      // the film: every line is made beforehand
    frame = 0;
    begun = 0;
    if (film)
    {
        if (directory_exists("show")) directory_destroy("show");
        directory_create("show");
        times = file_text_open_write("show/times.txt");
        for (var _i = 0; _i < array_length(lines); _i++) array_push(made, piper_speak(cast[lines[_i].who].voice, lines[_i].text, piper_speak_options(options[lines[_i].who]), function(_e) {}));
    }

    static cut_to = function(_shot, _at_once)
    {
        aim = _shot;
        if (!_at_once) return;
        var _s = shots[_shot];
        for (var _k = 0; _k < 3; _k++) { eye[_k] = _s[0][_k]; at[_k] = _s[1][_k]; }
        near = _s[2];
    };
    aim = 0;

    /// One frame. _said: the line that is heard, or undefined; _mouth: of it
    static act = function(_dt, _said, _mouth)
    {
        clock += _dt;
        var _quick = 1 - exp(-_dt * 30);
        for (var _i = 0; _i < 2; _i++)
        {
            var _m = mouths[_i], _on = _said != undefined && _said.who == _i;
            _m.open = lerp(_m.open, _on ? _mouth.open : 0, _quick);
            _m.wide = lerp(_m.wide, _on ? _mouth.wide : 0, _quick);
            _m.round_ = lerp(_m.round_, _on ? _mouth.round : 0, _quick);
            _m.loud = lerp(_m.loud, _on ? _mouth.loudness : 0, 1 - exp(-_dt * 9));
        }
        wing = lerp(wing, _said != undefined && variable_struct_exists(_said, "wing") ? 1 : 0, 1 - exp(-_dt * 5));
        // the camera never stands quite still
        var _s = shots[aim], _k = 1 - exp(-_dt * 1.2);
        near = lerp(near, _s[2] * 1.06, _k * 0.25);
        for (var _j = 0; _j < 3; _j++) { eye[_j] = lerp(eye[_j], _s[0][_j], _k); at[_j] = lerp(at[_j], _s[1][_j], _k); }
        eye[0] += sin(clock * 0.4) * 0.0015;
    };

    static update = function()
    {
        var _dt = min(delta_time / 1000000, 0.1);
        if (film) { film_step(); return; }
        for (var _i = 0; _i < 2; _i++) cast[_i].update();
        var _s = line >= 0 ? cast[lines[line].who] : undefined, _busy = _s != undefined && _s.is_talking();
        act(_dt, _busy && _s.time > 0 ? lines[line] : undefined, _busy ? _s.mouth : undefined);
        if (global.piper_autotest)
        {
            // the picture: in the middle of a vowel of the first line
            if (line == 0 && !shot && _s.time > 0.8 && mouths[0].open > 0.45)
            {
                shot = true;
                piper_screenshot("ship");
            }
            if (line == 1 && _s.time > 0.8)
            {
                piper_check("page: the treasure map", shot, "no open mouth was seen");
                piper_autotest_next();
                return;
            }
        }
        if (_busy) return;
        wait -= _dt;
        if (wait > 0) return;
        line++;
        if (line >= array_length(lines)) { line = -1; wait = 3; cut_to(0, false); return; }
        wait = line == 2 ? 0.55 : 0.28;
        cut_to(lines[line].shot, line > 0);
        cast[lines[line].who].say(lines[line].text);
    };

    /// The film: 30 pictures a second, silently; the speech goes into show/<line>.wav, when it begins into show/times.txt
    static film_step = function()
    {
        if (made[0] <= 0) { show_debug_message("film failed: " + piper_last_error()); game_end(); return; }
        for (var _i = 0; _i < array_length(made); _i++)
        {
            var _state = piper_utterance_get_info(made[_i]);
            if (_state.sentences_done < _state.sentence_count || _state.sentence_count == 0 || _state.sample_count == 0) return;
        }
        var _now = frame / 30;
        if (line < 0 ? _now > 0.7 : _now > begun + piper_utterance_get_info(made[line]).seconds + (line == 1 || line == 4 ? 0.45 : 0.2))
        {
            if (line + 1 < array_length(lines))
            {
                line++;
                begun = _now;
                if (piper_utterance_save_wav(made[line], game_save_id + "show/" + string(line) + ".wav") != PiperStatus.Ok) show_debug_message("film failed: " + piper_last_error());
                file_text_write_string(times, $"{_now}\n");
                cut_to(lines[line].shot, line > 0);
            }
            else if (_now > begun + piper_utterance_get_info(made[line]).seconds + 1.6)
            {
                file_text_close(times);
                game_end();
                film = false;
                return;
            }
        }
        var _in = line >= 0 && _now - begun < piper_utterance_get_info(made[line]).seconds;
        act(1 / 30, _in ? lines[line] : undefined, _in ? piper_utterance_get_mouth(made[line], _now - begun) : undefined);
    };

    static picture = function(_pixels)
    {
        if (surface_exists(canvas) && surface_get_width(canvas) != _pixels) surface_free(canvas);
        var _h = round(_pixels * 9 / 16), _t = clock, _sh = shd_piper_ship;
        if (!surface_exists(canvas)) canvas = surface_create(_pixels, _h);
        var _m = mouths[0], _p = mouths[1];
        var _set = function(_name, _a, _b, _c, _d) { shader_set_uniform_f(shader_get_uniform(shd_piper_ship, _name), _a, _b, _c, _d); };
        surface_set_target(canvas);
        shader_set(_sh);
        _set("u_view", 16 / 9, _t, near, 0.012 * sin(_t * 0.8));
        shader_set_uniform_f(shader_get_uniform(_sh, "u_eye"), eye[0], eye[1], eye[2]);
        shader_set_uniform_f(shader_get_uniform(_sh, "u_at"), at[0], at[1], at[2]);
        _set("u_mouth", min(_m.open * 1.5, 1), _m.wide, _m.round_, _m.loud);
        _set("u_man", -0.36 + 0.10 * sin(_t * 0.7) + 0.12 * _m.loud * sin(_t * 2.9), 0.04 * sin(_t * 1.1) + 0.10 * _m.loud * sin(_t * 5.1), 0.04 * sin(_t * 0.6) + 0.05 * _m.loud * sin(_t * 3.7), frac(_t * 0.27 + 0.1 * sin(_t)) > 0.965 ? 1 : 0);
        _set("u_beak", clamp(_p.open * 1.7, 0, 1), _p.loud, wing * (0.85 + 0.15 * sin(_t * 7)), frac(_t * 0.33 + 0.4 + 0.1 * sin(_t * 1.3)) > 0.965 ? 1 : 0);
        _set("u_bird", 0.46 + 0.14 * sin(_t * 1.3) + 0.10 * _p.loud * sin(_t * 4.3), 0.05 * sin(_t * 1.7) - 0.10 * _p.loud * sin(_t * 6.1), 0.10 * sin(_t * 0.9) + 0.08 * _p.loud * sin(_t * 3.3), 0.03 * _p.loud * abs(sin(_t * 8)));
        gpu_set_blendenable(false);
        draw_primitive_begin_texture(pr_trianglestrip, -1);
        draw_vertex_texture(0, 0, 0, 0);
        draw_vertex_texture(_pixels, 0, 1, 0);
        draw_vertex_texture(0, _h, 0, 1);
        draw_vertex_texture(_pixels, _h, 1, 1);
        draw_primitive_end();
        gpu_set_blendenable(true);
        shader_reset();
        surface_reset_target();
        return canvas;
    };

    static draw = function()
    {
        if (wide == 0) wide = film ? 1280 : piper_best_width([360, 480, 640, 800, 960, 1280], method(self, function(_p) { return picture(_p); }));
        picture(wide);
        gpu_set_tex_filter(true);
        draw_surface_stretched(canvas, 0, 0, 1280, 720);
        gpu_set_tex_filter(false);
        if (line < 0) return film ? film_save() : undefined;
        // what is said, word by word
        var _l = lines[line], _s = cast[_l.who], _said = 0, _w = undefined;
        if (film) { var _now = piper_utterance_get_mouth(made[line], frame / 30 - begun); if (_now.word >= 0) _w = piper_utterance_get_word(made[line], _now.word); }
        else _w = _s.get_word();
        if (_w != undefined) _said = _w.text_position + _w.text_length - 1;
        draw_set_font(global.piper_font_big);
        var _all = string_width(_l.text), _x = 640 - _all / 2, _pos = 1, _words = string_split(_l.text, " ");
        draw_set_alpha(0.55);
        draw_set_colour(c_black);
        draw_roundrect_ext(_x - 26, 624, _x + _all + 26, 680, 24, 24, false);
        draw_set_alpha(1);
        for (var _i = 0; _i < array_length(_words); _i++)
        {
            piper_text(_x, 632, _words[_i], _pos <= _said ? (_l.who == 0 ? make_colour_rgb(255, 214, 140) : make_colour_rgb(255, 150, 130)) : make_colour_rgb(190, 194, 206));
            _x += string_width(_words[_i] + " ");
            _pos += string_length(_words[_i]) + 1;
        }
        draw_set_font(global.piper_font);
        if (film) film_save();
        else if (_s.error_message != "") piper_text(40, 60, _s.error_message, c_yellow);
        else if (_s.is_talking() && _s.time == 0) piper_text(40, 60, "loading the voice ...", c_ltgray);
    };
    static film_save = function()
    {
        screen_save("show/" + string_replace_all(string_format(frame, 4, 0), " ", "0") + ".png");
        frame++;
    };

    static destroy = function()
    {
        for (var _i = 0; _i < 2; _i++) cast[_i].destroy();
        if (surface_exists(canvas)) surface_free(canvas);
    };
}
