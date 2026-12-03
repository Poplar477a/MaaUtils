# POSIX logger time-formatting regression tests

These tests cover the timestamp path that every `LogDebug`/`LogError` call takes on
non-Windows hosts: `format_now` and `format_now_for_filename` in `include/MaaUtils/Time.hpp`,
plus the flush counter in `Logger::count_and_check_flush`.

They are designed to run under ThreadSanitizer, because the failures they guard against are
data races inside libc rather than wrong output on a single thread.

| Test | What it pins down |
| --- | --- |
| `logger_time_concurrency` | 8 threads formatting simultaneously produce only well-formed timestamps, and a second DSO formatting at the same time shares the same lock. |
| `logger_time_dlopen` | Two plugins loaded `RTLD_LOCAL` (each with its own copy of the inline header) still serialize through the one exported helper in `libMaaUtils`. |
| `logger_timezone_refresh` | A `TZ` change made at runtime is reflected in the next timestamp; `localtime_r` by itself does not guarantee this. |
| `logger_time_failure` | When conversion fails the formatter returns `unix-<sec>-<usec>`; the code this replaces dereferenced `localtime()` unchecked. |
| `logger_flush_threshold` | The 1,000,000-line flush trigger fires exactly once across threads. |

## Status

This project is **standalone: it is not wired into the `MaaUtils` build or into CI**, following the
existing `test/iostream` layout. Build and run it by hand as below; a pull request will not execute
it. The POSIX guard at the top of `CMakeLists.txt` exists because four of the five tests would
otherwise report `not_applicable` and exit 0 on Windows.

## Running

The library under test has to be built first, and the same ABI must be used for both sides.
From a Linux host with the repository's MaaDeps bundle unpacked:

```sh
cmake -S source/MaaUtils/test/logger -B build-logger-tests \
    -DMAAUTILS_LIBRARY=<path>/libMaaUtils.so \
    -DMEOJSON_INCLUDE_DIR=source/MaaUtils/include \
    -DBOOST_INCLUDE_DIR=<path>/maa-x64-linux/include \
    -DOpenCV_INCLUDE_DIR=<path>/maa-x64-linux/include/opencv4
cmake --build build-logger-tests
ctest --test-dir build-logger-tests --output-on-failure
```

`MAAUTILS_LIBRARY` is required: these tests exercise the shipped library, they do not recompile
`Logger.cpp` from source. `logger_time_failure_test` deliberately defines its own `localtime_r`,
so it must link against the real library rather than a stub.

For the race checks, add the sanitizer flags and let TSan report instead of stopping:

```sh
    -DCMAKE_CXX_FLAGS='-g -O1 -fsanitize=thread -fno-omit-frame-pointer' \
    -DCMAKE_EXE_LINKER_FLAGS='-fsanitize=thread'
TSAN_OPTIONS=halt_on_error=0:exitcode=66 ctest --test-dir build-logger-tests --output-on-failure
```

With that setup the pre-fix code exits 66 with race reports on `localtime`, `log_count_` and the
per-DSO mutex for `logger_time_concurrency`, `logger_time_dlopen` and, in the integrated run,
`count_and_check_flush`; the fixed code exits 0 with no reports.

The remaining two tests are single-threaded behaviour checks, not race checks, so they do not go red
under the pre-fix code. `logger_timezone_refresh` catches the narrower bug of calling `localtime_r`
without `tzset`; pre-fix `localtime()` refreshed the timezone itself, so it passed there too.
`logger_time_failure` overrides `localtime_r`, which the pre-fix code never called; its red side came
from an intermediate variant that returned an empty timestamp on failure.
