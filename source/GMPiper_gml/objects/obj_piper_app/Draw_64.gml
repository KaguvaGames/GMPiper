draw_set_font(global.piper_font);
draw_set_halign(fa_left);
draw_set_valign(fa_top);
if (room != rm_piper_menu && !global.piper_show)
{
    if (piper_button(1130, 12, 120, 34, "Menu") && !global.piper_autotest) room_goto(rm_piper_menu);
    piper_text(1040, 18, string(fps) + " fps", c_ltgray);
}
