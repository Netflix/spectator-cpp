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

## Comparing performance

`performance_tests/writer_performance_test/` measures recording through the writers: lines per second, how long a call
takes, CPU per line, and how many of the recorded lines arrive. It starts its own receiver in place of spectatord and
runs every configuration in a process of its own. No results are checked in; a comparison is always two runs on the
same machine, one on `main` (the baseline) and one on your branch. Its README explains every column and option.

### 1. Build in Release mode

Debug numbers say nothing, and the report header warns `NOT OPTIMIZED` when it was built without optimization. Keep
the Release build in its own directory, next to `cmake-build/`:

```shell
BUILD_DIR=cmake-build-release BUILD_TYPE=Release ./build.sh skiptest
```

The first build of a new directory compiles every dependency in Release mode, which takes several minutes. After
that, `build.sh` recompiles only what changed.

### 2. Choose the run

| Option    | What it measures                                                                             | Time        |
|-----------|----------------------------------------------------------------------------------------------|-------------|
| (none)    | Both writers, 1, 4 and 8 threads, three buffer sizes, the full-buffer policies, a paced load | ~4 minutes  |
| `--full`  | The same with 1 to 16 threads and two paced rates                                            | ~19 minutes |
| `--smoke` | Two configurations at a low rate; exits 1 if a recorded line does not arrive                 | seconds     |

To measure only what your change affects, narrow the run with `--writers udp|unix`, `--threads 1,4,8` and
`--buffers 0,8192` (`0` means unbuffered). `--seconds`, `--warmup` and `--repeats` (default 3) trade time for
precision. Add `--list` to print the configurations and the estimated time without running anything. Runs longer than
your command timeout have to run in the background.

### 3. Run the baseline, then your branch

```shell
PERF=cmake-build-release/performance_tests/writer_performance_test/writer_performance_test

git switch main
BUILD_DIR=cmake-build-release BUILD_TYPE=Release ./build.sh skiptest
$PERF --label main --csv /tmp/perf-main.csv

git switch my-branch
BUILD_DIR=cmake-build-release BUILD_TYPE=Release ./build.sh skiptest
$PERF --label my-change --csv /tmp/perf-my-change.csv --baseline /tmp/perf-main.csv
```

- Rebuild after every switch. Otherwise the second run measures the same code as the first.
- Commit or stash your changes before switching, so `main` is measured as it is.
- Keep the CSV files outside the repository. `.gitignore` doesn't cover them, so a CSV in the checkout can end up in
  a commit.
- Use the same options in both runs. `--baseline` matches configurations by the `key` column, and configurations
  without a match show `-`.

### 4. Read the comparison

- `vs baseline` is this run's median `lines/s` divided by the baseline's, per configuration: `1.25x` is 25% faster
  and `0.80x` is 20% slower. It compares only throughput. For latency (`call p50` to `longest`), `cpu/line`, `arrived`
  and `delay`, compare the two reports by eye.
- Check `spread`, the gap between the slowest and fastest repeat as a share of the median. A difference smaller than
  the spread of either run is noise. To see how noisy the machine is, run the baseline against its own CSV; the
  result should be close to `1.00x`.
- `arrived` under 100% means lines were lost. Under the `drop` policy that is expected. Under `block` or without
  buffering it is a bug, however fast the run was.

### Conditions for numbers you can trust

- Compare runs from the same machine only, with nothing else running on it. The receiver runs on the same machine and
  uses CPU too.
- Production runs on Linux, so check numbers that matter there on Linux.
- On macOS, Unix datagram sockets carry at most 2048 bytes by default, so the test measures the Unix writer with a
  512-byte buffer only. The configurations it leaves out are listed under the report.
- To measure a new writer setting, follow "Measuring a new setting of the writer" in the README. Settings left at
  their defaults keep the old keys, so the new run still compares with a baseline from `main`.

## Code style

- Format with `.clang-format`: Allman braces, 4-space indent, 120 columns, includes not sorted. Most existing files
  are not clang-format clean, so in them format only the lines you change, with `git clang-format` (it skips
  untracked files). Format new files whole, with `clang-format -i`.
