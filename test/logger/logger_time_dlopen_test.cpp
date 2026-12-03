#include <atomic>
#include <barrier>
#include <dlfcn.h>
#include <iostream>
#include <thread>
#include <vector>

int main(int argc, char** argv)
{
    if (argc != 3) {
        return 2;
    }
    void* first = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    void* second = dlopen(argv[2], RTLD_NOW | RTLD_LOCAL);
    if (!first || !second) {
        std::cerr << "dlopen failed: " << dlerror() << '\n';
        return 3;
    }
    using TestFunction = bool (*)();
    const auto first_fn = reinterpret_cast<TestFunction>(dlsym(first, "logger_time_peer_valid"));
    const auto second_fn = reinterpret_cast<TestFunction>(dlsym(second, "logger_time_peer_valid"));
    if (!first_fn || !second_fn) {
        return 4;
    }
    constexpr int kThreads = 8;
    constexpr int kIterations = 2000;
    std::barrier start(kThreads);
    std::atomic<int> errors { 0 };
    std::vector<std::thread> threads;
    for (int i = 0; i < kThreads; ++i) {
        threads.emplace_back([&, fn = i % 2 ? first_fn : second_fn] {
            start.arrive_and_wait();
            for (int j = 0; j < kIterations; ++j) {
                if (!fn()) {
                    errors.fetch_add(1, std::memory_order_relaxed);
                }
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }
    dlclose(second);
    dlclose(first);
    std::cout << "dlopen_local_modules=2 errors=" << errors.load() << '\n';
    return errors.load() == 0 ? 0 : 1;
}
