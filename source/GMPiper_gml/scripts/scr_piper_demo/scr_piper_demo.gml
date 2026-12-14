// GMPiper demo: the voices, the faces, GUI helpers, the log and the autotest switches.

// ---------------------------------------------------------------------------------------------------------------------
// Voices. tools/fetch_voices.py puts the files in datafiles/piper
// ---------------------------------------------------------------------------------------------------------------------

/// Loads a voice once and keeps it. Its number, at once; it may still be loading
function piper_demo_voice(_name)
{
    if (!variable_struct_exists(global.piper_voices, _name))
        global.piper_voices[$ _name] = piper_voice_load("piper/" + _name + ".onnx", undefined, function(_i)
        {
            if (!_i.ready) piper_log("voice " + string(_i.voice) + " failed: " + _i.error_message);
        });
    return global.piper_voices[$ _name];
}

// ---------------------------------------------------------------------------------------------------------------------
// A face with a mouth that follows the voice
// ---------------------------------------------------------------------------------------------------------------------

/// _look: { skin, hair, shirt, style } with style 0 short hair, 1 long hair, 2 bald with a beard, 3 bun
function PiperFace(_look) constructor
{
    look = _look;
    open = 0;
    wide = 0;
    round_ = 0;
    viseme = PiperViseme.Rest;
    energy = 0;
    blink = random(3);
    clock = random(10);

    /// _mouth: a PiperMouth
    static update = function(_mouth)
    {
        var _dt = delta_time / 1000000, _k = 1 - power(0.0000001, _dt * 2);
        open += (_mouth.open - open) * _k;
        wide += (_mouth.wide - wide) * _k;
        round_ += (_mouth.round - round_) * _k;
        energy += (_mouth.loudness - energy) * (1 - power(0.01, _dt * 2));
        viseme = _mouth.viseme;
        clock += _dt;
        blink -= _dt;
        if (blink < -0.14) blink = 1.5 + random(3);
    };

    /// _s: half the width of the head in pixels
    static draw = function(_x, _y, _s)
    {
        var _dark = merge_colour(look.skin, c_black, 0.22), _line = merge_colour(look.skin, c_black, 0.6);
        var _by = _y + 1.2 * _s;
        _y += sin(clock * 1.7) * 0.02 * _s - energy * 0.05 * _s;  // the head moves with the voice
        // body
        draw_set_colour(look.shirt);
        draw_roundrect_ext(_x - 1.25 * _s, _by + 0.12 * _s, _x + 1.25 * _s, _by + 1.6 * _s, 0.9 * _s, 0.9 * _s, false);
        draw_set_colour(_dark);
        draw_roundrect_ext(_x - 0.3 * _s, _by - 0.4 * _s, _x + 0.3 * _s, _by + 0.32 * _s, 0.3 * _s, 0.3 * _s, false);
        // hair behind the head
        draw_set_colour(look.hair);
        if (look.style == 1) draw_roundrect_ext(_x - 1.14 * _s, _y - 1.2 * _s, _x + 1.14 * _s, _y + 1.15 * _s, 1.5 * _s, 1.5 * _s, false);
        if (look.style == 3) draw_circle(_x, _y - 1.36 * _s, 0.42 * _s, false);
        if (look.style != 2) draw_ellipse(_x - 1.1 * _s, _y - 1.28 * _s, _x + 1.1 * _s, _y + 0.5 * _s, false);
        // head
        draw_set_colour(_dark);
        draw_circle(_x - 0.98 * _s, _y + 0.08 * _s, 0.17 * _s, false);
        draw_circle(_x + 0.98 * _s, _y + 0.08 * _s, 0.17 * _s, false);
        draw_set_colour(look.skin);
        draw_roundrect_ext(_x - _s, _y - 1.05 * _s, _x + _s, _y + (1.1 + 0.08 * open) * _s, 1.5 * _s, 1.6 * _s, false);
        // hair in front
        draw_set_colour(look.hair);
        if (look.style == 0)
        {
            draw_roundrect_ext(_x - 1.04 * _s, _y - 1.16 * _s, _x + 1.04 * _s, _y - 0.62 * _s, 0.7 * _s, 0.55 * _s, false);
            draw_triangle(_x - 1.02 * _s, _y - 0.85 * _s, _x - 0.1 * _s, _y - 0.8 * _s, _x - 1.0 * _s, _y - 0.28 * _s, false);
        }
        if (look.style == 1 || look.style == 3)
        {
            draw_triangle(_x, _y - 1.1 * _s, _x - 1.0 * _s, _y - 0.95 * _s, _x - 0.98 * _s, _y - 0.15 * _s, false);
            draw_triangle(_x, _y - 1.1 * _s, _x + 1.0 * _s, _y - 0.95 * _s, _x + 0.98 * _s, _y - 0.15 * _s, false);
            draw_roundrect_ext(_x - 1.0 * _s, _y - 1.2 * _s, _x + 1.0 * _s, _y - 0.82 * _s, 0.6 * _s, 0.36 * _s, false);
        }
        if (look.style == 2) draw_roundrect_ext(_x - 0.92 * _s, _y + 0.3 * _s, _x + 0.92 * _s, _y + (1.2 + 0.1 * open) * _s, 1.0 * _s, 0.9 * _s, false);
        // eyes
        var _ey = _y - 0.18 * _s, _lift = energy * 0.06 * _s;
        for (var _i = -1; _i <= 1; _i += 2)
        {
            var _ex = _x + _i * 0.42 * _s;
            if (blink < 0)
            {
                draw_set_colour(_line);
                draw_line_width(_ex - 0.17 * _s, _ey, _ex + 0.17 * _s, _ey, 0.05 * _s);
            }
            else
            {
                draw_set_colour(c_white);
                draw_ellipse(_ex - 0.2 * _s, _ey - 0.22 * _s, _ex + 0.2 * _s, _ey + 0.22 * _s, false);
                draw_set_colour(make_colour_rgb(34, 30, 40));
                draw_circle(_ex + sin(clock * 0.6) * 0.04 * _s, _ey + 0.02 * _s, 0.115 * _s, false);
                draw_set_colour(c_white);
                draw_circle(_ex + 0.04 * _s + sin(clock * 0.6) * 0.04 * _s, _ey - 0.04 * _s, 0.035 * _s, false);
            }
            draw_set_colour(look.style == 2 ? _line : merge_colour(look.hair, c_black, 0.25));
            draw_line_width(_ex - 0.2 * _s, _ey - (_i < 0 ? 0.34 : 0.36) * _s - _lift, _ex + 0.2 * _s, _ey - (_i < 0 ? 0.36 : 0.34) * _s - _lift, 0.07 * _s);
        }
        // nose
        draw_set_colour(_dark);
        draw_ellipse(_x - 0.11 * _s, _y + 0.08 * _s, _x + 0.11 * _s, _y + 0.25 * _s, false);
        draw_mouth(_x, _y + 0.6 * _s, _s);
        draw_set_colour(c_white);
    };

    static draw_mouth = function(_x, _y, _s)
    {
        var _w = (0.36 + 0.16 * wide - 0.19 * round_) * _s, _up = (0.015 + 0.13 * open + 0.05 * round_) * _s, _down = (0.02 + 0.32 * open + 0.06 * round_) * _s;
        var _lips = merge_colour(look.skin, make_colour_rgb(170, 40, 50), 0.6);
        __blob(_x, _y, _w + 0.06 * _s, _up + 0.055 * _s, _down + 0.07 * _s, _lips);
        if (_down + _up < 0.06 * _s) return;
        __blob(_x, _y, _w, _up, _down, make_colour_rgb(70, 18, 28));
        // tongue: low, or between the teeth
        if (viseme == PiperViseme.Tongue || open > 0.35) __blob(_x, _y + _down * (viseme == PiperViseme.Tongue ? 0.25 : 0.6), _w * 0.6, _down * 0.3, _down * 0.38, make_colour_rgb(214, 96, 104));
        // upper teeth
        if (round_ < 0.6) __blob(_x, _y - _up * 0.35, _w * 0.8, _up * 0.5, min(_down * 0.45, 0.07 * _s), make_colour_rgb(246, 244, 238));
    };

    /// Half ellipses with one width and two heights
    static __blob = function(_x, _y, _w, _up, _down, _col)
    {
        draw_primitive_begin(pr_trianglefan);
        draw_vertex_colour(_x, _y, _col, 1);
        for (var _i = 0; _i <= 32; _i++)
        {
            var _a = _i / 32 * 2 * pi, _sy = sin(_a);
            draw_vertex_colour(_x + cos(_a) * _w, _y + _sy * (_sy < 0 ? _up : _down), _col, 1);
        }
        draw_primitive_end();
    };
}

/// Subtitles: the text, and what has been said so far in white. Returns the height
function piper_draw_subtitles(_x, _y, _w, _text, _speaker)
{
    // break the text into lines of words, with the place of each word in the text
    var _line_h = 34, _pos = 1, _px = _x, _py = _y, _said = 0;
    var _word = _speaker.get_word();
    if (_word != undefined) _said = _word.text_position + _word.text_length - 1;
    var _words = string_split(_text, " ");
    for (var _i = 0; _i < array_length(_words); _i++)
    {
        var _t = _words[_i], _tw = string_width(_t + " ");
        if (_px + _tw > _x + _w && _px > _x)
        {
            _px = _x;
            _py += _line_h;
        }
        piper_text(_px, _py, _t, _pos <= _said ? c_white : make_colour_rgb(130, 138, 156));
        _px += _tw;
        _pos += string_length(_t) + 1;
    }
    return _py + _line_h - _y;
}

// ---------------------------------------------------------------------------------------------------------------------
// GUI
// ---------------------------------------------------------------------------------------------------------------------

/// Draws text with a dark shadow
function piper_text(_x, _y, _str, _col = c_white)
{
    draw_set_colour(c_black);
    draw_text(_x + 1, _y + 1, _str);
    draw_set_colour(_col);
    draw_text(_x, _y, _str);
    draw_set_colour(c_white);
}

/// A button in GUI space; returns true when it is clicked this frame
function piper_button(_x, _y, _w, _h, _label, _selected = false)
{
    var _over = point_in_rectangle(device_mouse_x_to_gui(0), device_mouse_y_to_gui(0), _x, _y, _x + _w, _y + _h);
    draw_set_colour(_selected ? make_colour_rgb(60, 120, 200) : (_over ? make_colour_rgb(70, 76, 90) : make_colour_rgb(40, 44, 52)));
    draw_roundrect_ext(_x, _y, _x + _w, _y + _h, 10, 10, false);
    draw_set_colour(c_white);
    draw_set_halign(fa_center);
    draw_set_valign(fa_middle);
    draw_text(_x + _w / 2, _y + _h / 2, _label);
    draw_set_halign(fa_left);
    draw_set_valign(fa_top);
    return _over && mouse_check_button_pressed(mb_left);
}

/// A slider in GUI space; returns the value
function piper_slider(_x, _y, _w, _label, _value, _min, _max)
{
    piper_text(_x, _y, _label + "  " + string_format(_value, 1, 2), c_ltgray);
    var _mx = device_mouse_x_to_gui(0), _my = device_mouse_y_to_gui(0);
    draw_set_colour(make_colour_rgb(40, 44, 52));
    draw_roundrect_ext(_x, _y + 30, _x + _w, _y + 38, 8, 8, false);
    if (mouse_check_button(mb_left) && point_in_rectangle(_mx, _my, _x - 12, _y + 20, _x + _w + 12, _y + 48))
        _value = round(lerp(_min, _max, clamp((_mx - _x) / _w, 0, 1)) * 20) / 20;
    draw_set_colour(make_colour_rgb(90, 160, 250));
    draw_circle(_x + (_value - _min) / (_max - _min) * _w, _y + 34, 10, false);
    draw_set_colour(c_white);
    return _value;
}

// ---------------------------------------------------------------------------------------------------------------------
// Autotest
// ---------------------------------------------------------------------------------------------------------------------

function piper_log(_str)
{
    show_debug_message("GMPIPER " + _str);
    array_push(global.piper_log_lines, _str);
    var _f = file_text_open_write("gmpiper_autotest_log.txt");
    if (_f < 0) return;
    for (var _i = 0; _i < array_length(global.piper_log_lines); _i++)
    {
        file_text_write_string(_f, global.piper_log_lines[_i]);
        file_text_writeln(_f);
    }
    file_text_close(_f);
}

function piper_screenshot(_tag)
{
    // in a browser the test script takes the picture when it sees the line in the console
    if (os_browser == browser_not_a_browser) screen_save("gmpiper_autotest_" + _tag + ".png");
    piper_log("screenshot " + _tag);
}

/// Autotest: the self-test, then every page (each takes a screenshot and calls this again), then ends
function piper_autotest_next()
{
    global.piper_auto_index++;
    if (global.piper_auto_index < array_length(global.piper_pages))
    {
        global.piper_page = global.piper_auto_index;
        if (room == rm_piper_page) room_restart();
        else room_goto(rm_piper_page);
        return;
    }
    global.piper_autotest = false;    // browsers go on, and Android needs a moment to close
    piper_log("done RESULT=" + (global.piper_failed == 0 ? "PASS" : "FAIL") + " passed=" + string(global.piper_passed) + " failed=" + string(global.piper_failed));
    if (os_browser == browser_not_a_browser) game_end();
}

function piper_check(_name, _cond, _detail = "")
{
    if (_cond)
    {
        global.piper_passed++;
        piper_log("PASS " + _name);
    }
    else
    {
        global.piper_failed++;
        piper_log("FAIL " + _name + (_detail != "" ? ": " + string(_detail) : ""));
    }
    return _cond;
}

function piper_check_eq(_name, _got, _want)
{
    return piper_check(_name, _got == _want, "got " + string(_got) + ", want " + string(_want));
}

function piper_check_near(_name, _got, _want, _tol)
{
    return piper_check(_name, is_numeric(_got) && abs(_got - _want) <= _tol, "got " + string(_got) + ", want " + string(_want) + " +- " + string(_tol));
}
