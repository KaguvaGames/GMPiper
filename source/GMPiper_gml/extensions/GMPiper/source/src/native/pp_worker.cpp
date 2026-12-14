#include "pp_worker.h"

#include "core/pp_engine.h"

#include <condition_variable>
#include <mutex>
#include <thread>

namespace gpp::worker
{
    namespace
    {
        struct Worker
        {
            std::mutex lock;
            std::condition_variable news;
            std::thread thread;
            bool work = false, stop = false;

            bool stopping()
            {
                const std::lock_guard<std::mutex> hold(lock);
                return stop;
            }
            void run()
            {
                for (;;)
                {
                    {
                        std::unique_lock<std::mutex> hold(lock);
                        news.wait(hold, [this] { return work || stop; });
                        work = false;
                    }
                    while (!stopping() && engine::step()) {}
                    if (stopping()) return;
                }
            }
        };
        // Never destroyed: a game can end while the thread still works, and joining it while a DLL unloads hangs
        Worker& the()
        {
            static Worker* w = new Worker;
            return *w;
        }
    }

    void start()
    {
        Worker& w = the();
        if (w.thread.joinable()) return; // only the game's thread starts and stops it
        {
            const std::lock_guard<std::mutex> hold(w.lock);
            w.stop = false;
            w.work = true;
        }
        engine::on_work([&w] {
            {
                const std::lock_guard<std::mutex> hold(w.lock);
                w.work = true;
            }
            w.news.notify_one();
        });
        w.thread = std::thread([&w] { w.run(); });
    }

    void stop()
    {
        Worker& w = the();
        if (!w.thread.joinable()) return;
        {
            const std::lock_guard<std::mutex> hold(w.lock);
            w.stop = true;
        }
        w.news.notify_one();
        w.thread.join();
    }
}
