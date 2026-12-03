#include <iostream>
#include <string>

#include "MaaUtils/Time.hpp"

#ifndef _WIN32
extern "C" tm* localtime_r(const time_t*, tm*) noexcept
{
    return nullptr;
}
#endif

int main()
{
#ifdef _WIN32
    std::cout << "localtime_failure=not_applicable\n";
    return 0;
#else
    const std::string timestamp = MaaNS::format_now();
    const std::string filename = MaaNS::format_now_for_filename();
    const bool usable = !timestamp.empty() && !filename.empty() && filename.find_first_of("/\\:") == std::string::npos;
    std::cout << "usable_fallback=" << usable << " timestamp=" << timestamp << " filename=" << filename << '\n';
    return usable ? 0 : 1;
#endif
}
