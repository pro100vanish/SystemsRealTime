#include <chrono>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <time.h>

std::mutex cout_mutex;

void Func(std::string name) {
    constexpr int iterations = 10'000'000;
    constexpr int n = 10;
    volatile unsigned long long result = 0;

    for (int iter = 0; iter < iterations; ++iter) {
        unsigned long long fact = 1;
        for (int i = 2; i <= n; ++i) {
            fact *= i;
        }
        result = fact;
    }

    std::lock_guard<std::mutex> lock(cout_mutex);
    std::cout << name << ": 10! = " << result << std::endl;
}

int main() {
    clock_t cpu_start_seq = clock();
    auto wall_start_seq = std::chrono::high_resolution_clock::now();

    Func("s1");
    Func("s2");

    auto wall_end_seq = std::chrono::high_resolution_clock::now();
    clock_t cpu_end_seq = clock();

    std::chrono::duration<double> wall_seq = wall_end_seq - wall_start_seq;
    double cpu_seq = (double)(cpu_end_seq - cpu_start_seq) / CLOCKS_PER_SEC;
    std::cout << "Sequential wall time: " << wall_seq.count() << " s" << std::endl;
    std::cout << "Sequential clock() time: " << cpu_seq << " s" << std::endl;

    clock_t cpu_start_par = clock();
    auto wall_start_par = std::chrono::high_resolution_clock::now();

    std::thread thread1(Func, "t1");
    std::thread thread2(Func, "t2");
    thread1.join();
    thread2.join();

    auto wall_end_par = std::chrono::high_resolution_clock::now();
    clock_t cpu_end_par = clock();

    std::chrono::duration<double> wall_par = wall_end_par - wall_start_par;
    double cpu_par = (double)(cpu_end_par - cpu_start_par) / CLOCKS_PER_SEC;
    std::cout << "Parallel wall time: " << wall_par.count() << " s" << std::endl;
    std::cout << "Parallel clock() time: " << cpu_par << " s" << std::endl;

    return 0;
}
