#include <iostream>
#include <string>

#ifndef _WIN32
#include <cstdlib>
#include <ctime>
#endif

#include "MaaUtils/Time.hpp"

int main()
{
#ifdef _WIN32
    std::cout << "timezone_refresh=not_applicable\n";
    return 0;
#else
    if (::setenv("TZ", "UTC0", 1) != 0) {
        return 2;
    }
    ::tzset();
    const std::string initial = MaaNS::format_now();
    if (::setenv("TZ", "UTC-12", 1) != 0) {
        return 2;
    }
    const std::string observed = MaaNS::format_now();
    const std::string filename_observed = MaaNS::format_now_for_filename();
    ::tzset();
    const std::string expected = MaaNS::format_now();
    const std::string filename_expected = MaaNS::format_now_for_filename();
    const bool refreshed = observed.size() >= 13 && filename_observed.size() >= 13 && expected.size() >= 13
                           && filename_expected.size() >= 13 && observed.substr(0, 13) == expected.substr(0, 13)
                           && filename_observed.substr(0, 13) == filename_expected.substr(0, 13);
    // Without this second half a formatter that ignored TZ entirely would still pass: both sides of
    // the comparison would carry the same frozen clock.
    const bool shifted = initial.size() >= 13 && initial.substr(0, 13) != observed.substr(0, 13);
    std::cout << "timezone_refresh=" << refreshed << " timezone_shifted=" << shifted << " initial=" << initial << " observed=" << observed
              << " expected=" << expected << " filename_observed=" << filename_observed << " filename_expected=" << filename_expected
              << '\n';
    return refreshed && shifted ? 0 : 1;
#endif
}
