#pragma once

#ifdef _WIN32
#include "SafeWindows.hpp"
#else
#include <fcntl.h>
#include <sys/time.h>
#include <time.h>
#endif

#include <chrono>
#include <format>
#include <string>

#include "MaaUtils/Conf.h"
#include "MaaUtils/Port.h"

// Possible related issue https://github.com/llvm/llvm-project/issues/99982

MAA_NS_BEGIN

#ifndef _WIN32
namespace time_detail
{
// The lock is a function in libMaaUtils rather than a mutex in this header; see the rationale at
// the definition in source/Logger/Logger.cpp. Keeping it out of the header means this file is no
// longer self-contained on POSIX: a module built against it needs libMaaUtils at link time, and an
// older libMaaUtils without the symbol makes dlopen of that module fail with an undefined symbol.
// The name is snake_case with a maa_utils_ prefix, matching internal C ABI symbols rather than the
// public Maa<Module><Action> API, because extern "C" puts it in the global namespace regardless of
// the enclosing namespace and a C++ name would tie callers to one standard library's mangling.
// On conversion failure the callers keep the raw gettimeofday fields; the code this replaces
// dereferenced localtime() unchecked, so a failure was a null dereference, not an empty string.
extern "C" MAA_UTILS_API bool maa_utils_local_time_with_tz_refresh(const time_t* nowtime, tm* result);
} // namespace time_detail
#endif

inline std::string format_now()
{
    constexpr std::string_view kFormat = "{:0>4}-{:0>2}-{:0>2} {:0>2}:{:0>2}:{:0>2}.{:0>3}";

#ifdef _WIN32
    SYSTEMTIME sys {};
    GetLocalTime(&sys);
    return std::format(kFormat, sys.wYear, sys.wMonth, sys.wDay, sys.wHour, sys.wMinute, sys.wSecond, sys.wMilliseconds);
#else
    timeval tv = {};
    gettimeofday(&tv, nullptr);
    time_t nowtime = tv.tv_sec;
    tm tm_info {};
    if (!time_detail::maa_utils_local_time_with_tz_refresh(&nowtime, &tm_info)) {
        return std::format("unix-{}-{:0>6}", nowtime, tv.tv_usec);
    }
    return std::format(
        kFormat,
        tm_info.tm_year + 1900,
        tm_info.tm_mon + 1,
        tm_info.tm_mday,
        tm_info.tm_hour,
        tm_info.tm_min,
        tm_info.tm_sec,
        tv.tv_usec / 1000);
#endif
}

inline std::string format_now_for_filename()
{
    constexpr std::string_view kFormat = "{:0>4}.{:0>2}.{:0>2}-{:0>2}.{:0>2}.{:0>2}.{}";

#ifdef _WIN32
    SYSTEMTIME sys {};
    GetLocalTime(&sys);
    return std::format(kFormat, sys.wYear, sys.wMonth, sys.wDay, sys.wHour, sys.wMinute, sys.wSecond, sys.wMilliseconds);
#else
    timeval tv = {};
    gettimeofday(&tv, nullptr);
    time_t nowtime = tv.tv_sec;
    tm tm_info {};
    if (!time_detail::maa_utils_local_time_with_tz_refresh(&nowtime, &tm_info)) {
        return std::format("unix-{}-{:0>6}", nowtime, tv.tv_usec);
    }
    return std::format(
        kFormat,
        tm_info.tm_year + 1900,
        tm_info.tm_mon + 1,
        tm_info.tm_mday,
        tm_info.tm_hour,
        tm_info.tm_min,
        tm_info.tm_sec,
        tv.tv_usec / 1000);
#endif
}

template <typename duration_t = std::chrono::milliseconds>
inline duration_t duration_since(const std::chrono::steady_clock::time_point& start_time)
{
    return std::chrono::duration_cast<duration_t>(std::chrono::steady_clock::now() - start_time);
}

MAA_NS_END
