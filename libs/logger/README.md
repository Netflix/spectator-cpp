# Spectator Logger

`spectator::Logger` is a thin wrapper around an spdlog async logger named `spectator`, which writes to stdout. The
library uses it for its own messages.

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

The functions are `debug`, `info`, `warn` and `error`. The default level is `info`. To change it, for example to keep
only the library's warnings and errors, call this before creating the `WriterConfig`, `Config` and `Registry`:

```cpp
spectator::Logger::GetLogger()->set_level(spdlog::level::warn);
```
