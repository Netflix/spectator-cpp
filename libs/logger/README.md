# Spectator Logger

`spectator::Logger` is a thin wrapper around an spdlog async logger named `spectator`, which writes to stdout. The
library's sources use it for their own messages. The logger has its own thread and is not registered with spdlog, so a
project's own use of spdlog does not affect it: `spdlog::set_level()`, `spdlog::shutdown()` and a logger of the same
name leave it as it is. It is internal: `logger.h` is not on the include path of projects that use the library, since it
includes spdlog.

## Usage

```cpp
#include <logger.h>

#include <string>

void Example(const std::string& username)
{
    using spectator::Logger;

    Logger::info("Application started");
    Logger::warn("User {} logged in", username);  // fmt format string
}
```

The functions are `debug`, `info`, `warn` and `error`. The default level is `info`. Projects that use the library change
it with `SetLogLevel` from `registry.h`, for example to keep only the library's warnings and errors. Call it before
creating the `WriterConfig`, `Config` and `Registry`:

```cpp
#include <registry.h>

spectator::SetLogLevel(spectator::LogLevel::Warn);
```
