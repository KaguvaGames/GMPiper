if (global.piper_autotest && room == rm_piper_menu) room_goto(rm_piper_tests);
if (!global.piper_autotest && room != rm_piper_menu && keyboard_check_pressed(vk_escape)) room_goto(rm_piper_menu);
