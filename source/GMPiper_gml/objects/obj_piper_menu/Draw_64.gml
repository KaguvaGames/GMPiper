draw_set_font(global.piper_font_big);
piper_text(40, 26, "GMPiper");
draw_set_font(global.piper_font);
piper_text(40, 66, "Text to speech on this device. Version " + piper_get_version() + ", ONNX Runtime " + piper_get_runtime_version(), c_ltgray);
if (piper_get_availability() != PiperStatus.Ok) piper_text(40, 92, piper_last_error(), c_yellow);
for (var _i = 0; _i < array_length(global.piper_pages); _i++)
{
    var _p = global.piper_pages[_i];
    if (piper_button(40, 140 + _i * 74, 280, 54, _p.title))
    {
        global.piper_page = _i;
        room_goto(rm_piper_page);
    }
    piper_text(350, 155 + _i * 74, _p.info, c_ltgray);
}
if (piper_button(40, 140 + array_length(global.piper_pages) * 74, 280, 54, "Self-test")) room_goto(rm_piper_tests);
piper_text(350, 155 + array_length(global.piper_pages) * 74, "Checks everything, with fixed texts", c_ltgray);
piper_text(40, 670, "No text leaves this device. Voices and their licences: docs/LICENSING.md", c_gray);
