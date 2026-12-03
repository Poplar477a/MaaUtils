#include "MaaUtils/Time.hpp"

#ifdef _WIN32
#define LOGGER_TEST_EXPORT __declspec(dllexport)
#else
#define LOGGER_TEST_EXPORT __attribute__((visibility("default")))
#endif

extern "C" LOGGER_TEST_EXPORT bool logger_time_peer_valid()
{
    return !MaaNS::format_now().empty() && !MaaNS::format_now_for_filename().empty();
}
