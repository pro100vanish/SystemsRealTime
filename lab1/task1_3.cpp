#include <iostream>
#include <thread>
#include <mutex>
#include <string>
#include <chrono>

std::mutex console_mutex;

unsigned long long Factorial(int n) {
    unsigned long long result = 1;

    for (int i = 2; i <= n; i++) {
        result *= i;
    }

    return result;
}

void Func(std::string name) {
    const int count = 10000000;
    volatile int n = 10;

    unsigned long long sum = 0;

    for (int i = 0; i < count; i++) {
        sum += Factorial(n);
    }

    std::lock_guard<std::mutex> lock(console_mutex);

    std::cout << name << ": kontrolnaya summa = "
              << sum << std::endl;
}

int main() {
    std::cout << "Parallelnoe vypolnenie:" << std::endl;

    auto start = std::chrono::steady_clock::now();

    std::thread thread1(Func, "t1");
    std::thread thread2(Func, "t2");

    thread1.join();
    thread2.join();

    auto end = std::chrono::steady_clock::now();

    double parallel_time =
        std::chrono::duration<double>(end - start).count();

    std::cout << "Vremya v dvuh potokah: "
              << parallel_time << " sekund" << std::endl;

    std::cout << std::endl;
    std::cout << "Posledovatelnoe vypolnenie:" << std::endl;

    start = std::chrono::steady_clock::now();

    Func("t1");
    Func("t2");

    end = std::chrono::steady_clock::now();

    double sequential_time =
        std::chrono::duration<double>(end - start).count();

    std::cout << "Vremya posledovatelnogo vypolneniya: "
              << sequential_time << " sekund" << std::endl;

    return 0;
}