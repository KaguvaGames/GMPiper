checks.update();
if (checks.done && !finished)
{
    finished = true;
    piper_log("checks so far: passed=" + string(global.piper_passed) + " failed=" + string(global.piper_failed));
    if (global.piper_autotest) piper_autotest_next();
}
