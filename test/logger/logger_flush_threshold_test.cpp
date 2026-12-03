#include <barrier>
#include <iostream>
#include <streambuf>
#include <string>
#include <thread>
#include <vector>

#include "MaaUtils/Logger.h"

namespace
{
class CountingBuffer : public std::streambuf
{
public:
    int flush_messages() const { return flush_messages_; }

protected:
    std::streamsize xsputn(const char* data, std::streamsize size) override
    {
        for (std::streamsize i = 0; i < size; ++i) {
            append(data[i]);
        }
        return size;
    }

    int_type overflow(int_type ch) override
    {
        if (!traits_type::eq_int_type(ch, traits_type::eof())) {
            append(traits_type::to_char_type(ch));
        }
        return traits_type::not_eof(ch);
    }

    int sync() override { return 0; }

private:
    void append(char c)
    {
        if (c == '\n') {
            if (line_.find("Too many logs, flushing...") != std::string::npos) {
                ++flush_messages_;
            }
            line_.clear();
        }
        else {
            line_.push_back(c);
        }
    }

    std::string line_;
    int flush_messages_ = 0;
};
} // namespace

int main()
{
    constexpr int kThreads = 8;
    // 8 x 125'001 = 1'000'008 calls, i.e. one full wrap of the 1'000'000 flush threshold plus a spare.
    constexpr int kIterations = 125001;
    auto& logger = MaaNS::LogNS::Logger::get_instance();
    logger.set_stdout_level(MaaNS::LogNS::level::debug);
    CountingBuffer output;
    std::streambuf* const original = std::cout.rdbuf(&output);
    std::barrier start(kThreads);
    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int i = 0; i < kThreads; ++i) {
        threads.emplace_back([&] {
            start.arrive_and_wait();
            for (int n = 0; n < kIterations; ++n) {
                logger.debug("logger-flush-threshold") << n;
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }
    std::cout.rdbuf(original);
    const int flushes = output.flush_messages();
    std::cout << "calls=" << kThreads * kIterations << " flushes=" << flushes << '\n';
    return flushes == 1 ? 0 : 1;
}
