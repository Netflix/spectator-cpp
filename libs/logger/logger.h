#pragma once

#include <cstddef>
#include <cstdlib>
#include <memory>
#include <utility>

#include <spdlog/async_logger.h>
#include <spdlog/details/thread_pool.h>
#include <spdlog/sinks/ansicolor_sink.h>

namespace spectator {

// The library's logger: an spdlog async logger named "spectator" that writes to stdout. The functions forward to it
// the way spdlog::info() and the others forward to spdlog's default logger. A message without arguments is not
// treated as a format string.
class Logger final
{
   public:
    static spdlog::logger* GetLogger() { return Instance().m_logger.get(); }

    template <typename T>
    static void debug(const T& msg)
    {
        GetLogger()->debug(msg);
    }

    template <typename T>
    static void info(const T& msg)
    {
        GetLogger()->info(msg);
    }

    template <typename T>
    static void warn(const T& msg)
    {
        GetLogger()->warn(msg);
    }

    template <typename T>
    static void error(const T& msg)
    {
        GetLogger()->error(msg);
    }

    template <typename... Args>
    static void debug(spdlog::format_string_t<Args...> fmt, Args&&... args)
    {
        GetLogger()->debug(fmt, std::forward<Args>(args)...);
    }

    template <typename... Args>
    static void info(spdlog::format_string_t<Args...> fmt, Args&&... args)
    {
        GetLogger()->info(fmt, std::forward<Args>(args)...);
    }

    template <typename... Args>
    static void warn(spdlog::format_string_t<Args...> fmt, Args&&... args)
    {
        GetLogger()->warn(fmt, std::forward<Args>(args)...);
    }

    template <typename... Args>
    static void error(spdlog::format_string_t<Args...> fmt, Args&&... args)
    {
        GetLogger()->error(fmt, std::forward<Args>(args)...);
    }

   private:
    // spdlog allocates every slot of the queue up front, about 400 bytes each: its default of 8192 slots costs about
    // 3.4 MiB. When the queue is full, the oldest message is dropped, so logging never blocks the caller.
    static constexpr std::size_t kQueueSize = 1024;

    // The logger has a thread pool of its own and is not registered with spdlog, so the application's own use of
    // spdlog (a logger of the same name, spdlog::set_level(), spdlog::shutdown()) does not affect it. The logger holds
    // only a weak reference to the pool.
    std::shared_ptr<spdlog::details::thread_pool> m_threadPool =
        std::make_shared<spdlog::details::thread_pool>(kQueueSize, 1);
    std::shared_ptr<spdlog::logger> m_logger =
        std::make_shared<spdlog::async_logger>("spectator", std::make_shared<spdlog::sinks::ansicolor_stdout_sink_mt>(),
                                               m_threadPool, spdlog::async_overflow_policy::overrun_oldest);

    Logger() { std::atexit(Shutdown); }

    // Created on first use and never destroyed, so code that logs while the process exits, such as a detached thread
    // or the destructor of a static object, does not use a destroyed logger.
    static Logger& Instance()
    {
        static Logger* const instance = new Logger();
        return *instance;
    }

    // Runs while the process exits, where a static Logger would be destroyed. Turns logging off, then sends the
    // messages still queued and stops the thread. Threads should stop logging before the process exits: a thread that
    // is logging at this moment either gets a line on stderr from spdlog ("async log: thread pool doesn't exist
    // anymore") in place of its message, or keeps the pool alive and stops its thread itself, while the process goes
    // on destroying static objects.
    static void Shutdown()
    {
        Logger& self = Instance();
        self.m_logger->set_level(spdlog::level::off);
        self.m_threadPool.reset();
    }
};

}  // namespace spectator
