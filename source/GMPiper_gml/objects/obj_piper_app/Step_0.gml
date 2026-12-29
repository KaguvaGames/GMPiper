if (global.piper_autotest && room == rm_piper_menu) room_goto(rm_piper_tests);
else if (!started && !global.piper_autotest && room == rm_piper_menu) room_goto(rm_piper_page);    // the demo starts with its first page
started = true;
if (!global.piper_autotest && room != rm_piper_menu && keyboard_check_pressed(vk_escape)) room_goto(rm_piper_menu);
