# AGENTS.md

spectator-cpp is a thin C++ client for [spectatord](https://github.com/Netflix-Skunkworks/spectatord). Each meter
update becomes one line of the spectatord text protocol, sent over a Unix domain socket or UDP. spectatord aggregates
and publishes; nothing is aggregated in-process. The project uses C++20, CMake and Conan 2 (spdlog, GoogleTest,
header-only Boost.Asio).

## Prerequisites

You need Python 3 with `venv` (for Conan, which `setup-venv.sh` installs), CMake 3.15 or newer, and a C++20 compiler:
gcc-15 on Linux, Apple clang on macOS. Conan builds the C++ dependencies, so you don't install them from the system.

On Ubuntu, gcc-15 comes from the toolchain PPA. These are the packages that CI and `Dockerfiles/Ubuntu.Dockerfile`
install:

```shell
sudo apt-get update && sudo apt-get install -y software-properties-common
sudo add-apt-repository -y ppa:ubuntu-toolchain-r/test
sudo apt-get update && sudo apt-get install -y build-essential cmake git python3 python3-venv \
    gcc-15 g++-15 binutils-dev libiberty-dev
```

On macOS, install the Xcode Command Line Tools (`xcode-select --install`) and CMake (`brew install cmake`).

## Build and test

```shell
./setup-venv.sh            # once: creates venv/ with the Conan version pinned in requirements.txt
source venv/bin/activate   # in every new shell, before build.sh
./build.sh                 # Debug build in cmake-build/, then runs every test
./build.sh skiptest        # build only
./build.sh clean           # delete cmake-build/ first
```

- When the build directory does not exist yet (first build, after `clean`, or a new `BUILD_DIR`), `build.sh` runs
  `conan install --build="*"`, which compiles every dependency from source, Boost included. This takes several minutes.
  Otherwise it skips Conan, so run `./build.sh clean` after changing `conanfile.py`.
- `BUILD_DIR` and `BUILD_TYPE` override `cmake-build` and `Debug`. Give each build type its own directory.
- `build.sh` edits `~/.conan2/profiles/default`: it sets `compiler.cppstd=23`, and on Linux `compiler.version=15`.
  On Linux it requires `gcc-15`/`g++-15`.
- Don't run `./build.sh clean --confirm` unless asked: it runs `conan remove "*"`, which empties the whole Conan cache,
  not only this project's packages.

Always build with `./build.sh`, not with `cmake` directly: it sets up the compiler, the Conan profile and the toolchain,
and on macOS it sets `MallocNanoZone=0`. After the first build, it only recompiles what changed. To work on one test,
build without running the suite, then run that test alone:

```shell
./build.sh skiptest
(cd cmake-build && ctest -R buffered_writer_test --output-on-failure)
cmake-build/libs/writer/writer_wrapper/buffered_writer_test --gtest_filter='BufferedWriterTest.Drop*'
```

## Layout

| Path                          | Contents                                                                                    |
|-------------------------------|---------------------------------------------------------------------------------------------|
| `spectator/registry.{h,cpp}`  | Public entry point: `Registry` and its `Create*` factories, `SetLogLevel`                   |
| `libs/config/`                | `Config`: `WriterConfig`, extra tags, `nf.container`/`nf.process` from the environment      |
| `libs/meter/meter_id/`        | `MeterId`: drops blank tags, replaces characters outside `-._A-Za-z0-9~^` with `_`          |
| `libs/meter/meter_types/`     | Header-only meters, one per file; `meter_types.h` includes them all                         |
| `libs/writer/writer_types/`   | Socket writers (`MemoryWriter`, `UDPWriter`, `UDSWriter`), `WriterType`, `FullBufferPolicy` |
| `libs/writer/writer_config/`  | `WriterConfig`: parses `memory`, `udp`, `unix` or a URL, or `SPECTATOR_OUTPUT_LOCATION`     |
| `libs/writer/writer_wrapper/` | The `Writer` singleton (`writer.cpp`) and its buffered mode (`buffered_writer.cpp`)         |
| `libs/logger/`, `libs/utils/` | The internal spdlog logger; `Singleton<T>`, `ParseProtocolLine` and other helpers           |
| `performance_tests/`          | Benchmarks, not run by CTest                                                                |

A meter update formats a line and calls `Writer::Write`. Without buffering, the calling thread sends the line at once.
With buffering, `buffered_writer::Record` appends it to the calling thread's own buffer, and a sender thread sends
the buffers.

## Code style

- Format with `.clang-format`: Allman braces, 4-space indent, 120 columns, includes not sorted. Most existing files
  are not clang-format clean, so in them format only the lines you change, with `git clang-format` (it skips
  untracked files). Format new files whole, with `clang-format -i`.
