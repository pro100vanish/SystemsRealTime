#include <iostream>
#include <thread>
#include <mutex>
#include <string>
#include <chrono>

std::mutex m;

void Func(std::string name) {
    long double i = 0;
    const long double step = 0.000000001L;

    auto start = std::chrono::steady_clock::now();

    while (std::chrono::duration<double>(
               std::chrono::steady_clock::now() - start)
               .count() < 1.0) {
        i += step;
    }

    m.lock();
    std::cout << name << ": " << i << std::endl;
    m.unlock();
}

int main() {
    std::thread thread1(Func, "t1");
    std::thread thread2(Func, "t2");
    std::thread thread3(Func, "t3");

    thread1.join();
    thread2.join();
    thread3.join();

    return 0;
}