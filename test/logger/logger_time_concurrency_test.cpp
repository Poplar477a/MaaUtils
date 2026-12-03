#include <atomic>
#include <barrier>
#include <cstddef>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include "MaaUtils/Logger.h"
#include "MaaUtils/Time.hpp"

extern "C" bool logger_time_peer_valid();

namespace
{
bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

bool valid_timestamp(const std::string& value)
{
    if (value.size() != 23 || value[4] != '-' || value[7] != '-' || value[10] != ' ' || value[13] != ':' || value[16] != ':'
        || value[19] != '.') {
        return false;
    }
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (i != 4 && i != 7 && i != 10 && i != 13 && i != 16 && i != 19 && !is_digit(value[i])) {
            return false;
        }
    }
    return true;
}

bool valid_filename_timestamp(const std::string& value)
{
    if (value.size() < 21 || value.size() > 23 || value[4] != '.' || value[7] != '.' || value[10] != '-' || value[13] != '.'
        || value[16] != '.' || value[19] != '.') {
        return false;
    }
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (i != 4 && i != 7 && i != 10 && i != 13 && i != 16 && i != 19 && !is_digit(value[i])) {
            return false;
        }
    }
    return true;
}
} // namespace

int main()
{
    constexpr int kThreads = 8;
    constexpr int kIterations = 2000;
    auto& logger = MaaNS::LogNS::Logger::get_instance();
    logger.set_stdout_level(MaaNS::LogNS::level::off);
    std::barrier start(kThreads);
    std::atomic<int> malformed = 0;
    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int i = 0; i < kThreads; ++i) {
        threads.emplace_back([&] {
            start.arrive_and_wait();
            for (int n = 0; n < kIterations; ++n) {
                if (!valid_timestamp(MaaNS::format_now()) || !valid_filename_timestamp(MaaNS::format_now_for_filename())
                    || !logger_time_peer_valid()) {
                    malformed.fetch_add(1, std::memory_order_relaxed);
                }
                logger.debug("logger-time-concurrency") << n;
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }
    const int errors = malformed.load(std::memory_order_relaxed);
    std::cout << "threads=" << kThreads << " iterations=" << kIterations << " malformed=" << errors << '\n';
    return errors == 0 ? 0 : 1;
}
