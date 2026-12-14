// GMPiper: the thread that runs the engine
#pragma once
namespace gpp::worker
{
    void start(); // safe to call often
    void stop();  // waits for the piece of work in hand
}
