#include <logger.h>

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <spdlog/sinks/base_sink.h>
#include <spdlog/sinks/null_sink.h>
#include <spdlog/spdlog.h>

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

using spectator::Logger;

namespace
{

constexpr auto kTimeout = std::chrono::seconds(5);

// Keeps the messages logged to it.
class LogCapture final : public spdlog::sinks::base_sink<std::mutex>
{
   public:
    // The messages logged up to now, once the logger has passed them on.
    std::vector<std::string> Messages()
    {
        EXPECT_TRUE(WaitForLogger()) << "the logger did not respond in time";
        const std::lock_guard<std::mutex> lock(mutex_);
        return m_messages;
    }

   protected:
    void sink_it_(const spdlog::details::log_msg& message) override
    {
        m_messages.emplace_back(message.payload.data(), message.payload.size());
    }

    void flush_() override
    {
        ++m_flushes;
        m_flushed.notify_all();
    }

   private:
    // The logger hands its messages to a thread of its own, which passes them on to the sinks. A flush goes the same
    // way, so once it has got here, so has everything that was logged before it.
    bool WaitForLogger()
    {
        std::unique_lock<std::mutex> lock(mutex_);
        const std::uint64_t flushesBefore = m_flushes;
        lock.unlock();
        Logger::GetLogger()->flush();
        lock.lock();
        return m_flushed.wait_for(lock, kTimeout, [this, flushesBefore] { return m_flushes > flushesBefore; });
    }

    // Guarded by mutex_ of the base class, which is held whenever sink_it_() and flush_() are called.
    std::vector<std::string> m_messages;
    std::uint64_t m_flushes = 0;
    std::condition_variable m_flushed;
};

// Runs in the death test child. The static object is created before the logger, so it is destroyed after the point
// where the logger shuts down, while the process exits.
void LogFromTheDestructorOfAStaticObjectAndExit()
{
    struct LogsWhenDestroyed
    {
        ~LogsWhenDestroyed() { Logger::error("logged while the process exits {}", 1); }
    };
    static LogsWhenDestroyed logsWhenDestroyed;

    Logger::info("logger created");
    std::exit(0);
}

}  // namespace

// Logging after the logger has shut down does nothing: the process does not crash, and spdlog does not report an
// error on stderr, such as "async log: thread pool doesn't exist anymore". Death test suites run before all other
// tests, so the logger does not exist yet when the child process is forked.
TEST(LoggerDeathTest, LogsWhileTheProcessExits)
{
    EXPECT_EXIT(LogFromTheDestructorOfAStaticObjectAndExit(), testing::ExitedWithCode(0),
                testing::Not(testing::HasSubstr("LOG ERROR")));
}

// The application's own use of spdlog does not affect the library's logger. One test, because the logger is created
// once per process, and the application's logger has to exist before that.
TEST(LoggerTest, IndependentOfTheApplicationsSpdlog)
{
    // The application already has a logger of the same name.
    spdlog::create<spdlog::sinks::null_sink_mt>("spectator");

    spdlog::logger* logger = Logger::GetLogger();
    ASSERT_NE(logger, nullptr);
    EXPECT_NE(logger, spdlog::get("spectator").get());

    // Nothing has been logged yet, so the logger's thread is not reading the list of sinks while it changes.
    auto capture = std::make_shared<LogCapture>();
    logger->sinks().push_back(capture);

    Logger::info("before {}", 1);

    // set_level() changes the level of every logger registered with spdlog, and shutdown() destroys spdlog's global
    // thread pool.
    spdlog::set_level(spdlog::level::off);
    spdlog::shutdown();

    Logger::info("after {}", 2);
    Logger::warn("a plain message");

    EXPECT_EQ(capture->Messages(), (std::vector<std::string>{"before 1", "after 2", "a plain message"}));
}
