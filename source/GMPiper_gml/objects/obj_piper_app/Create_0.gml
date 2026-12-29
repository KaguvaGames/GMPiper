/// The demo's persistent object: fonts, the page header, Escape goes back to the menu, the autotest.
global.piper_log_lines = [];
global.piper_passed = 0;
global.piper_failed = 0;
global.piper_page = 0;
global.piper_auto_index = -1;
global.piper_voices = {};
global.piper_autotest = environment_get_variable("GMPIPER_AUTOTEST") == "1";
for (var _i = 0; _i <= parameter_count(); _i++)
{
    if (string_pos("autotest", parameter_string(_i)) > 0) global.piper_autotest = true;
}
// GMPIPER_SHOW=1: writes the film of "The treasure map" to the folder show in the save folder
global.piper_show = os_browser == browser_not_a_browser && environment_get_variable("GMPIPER_SHOW") != "";
started = false;
// the self-test is silent: everything still plays, at volume 0
if (global.piper_autotest || global.piper_show) audio_master_gain(0);
// an unhandled GML error goes to the autotest log too (the runner's message box is not seen in a test run)
exception_unhandled_handler(function(_e)
{
    piper_log("GML ERROR " + string(_e.longMessage));
    piper_log("stack " + string(_e.stacktrace));
    piper_log("done RESULT=FAIL");
    return 0;
});
// Noto Sans, with the phonetic letters and the accents of Spanish (tools/make_fonts.py)
global.piper_font = fnt_piper_15;
global.piper_font_big = fnt_piper_20;
if (os_browser == browser_not_a_browser && display_aa >= 4) display_reset(4, true);
draw_set_circle_precision(64);
piper_pages_init();
piper_log("GMPiper " + piper_get_version() + ", ONNX Runtime " + piper_get_runtime_version() + ", os_type " + string(os_type) + ", autotest " + string(global.piper_autotest));
