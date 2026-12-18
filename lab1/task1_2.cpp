#include <iostream>
#include <time.h>

int main() {
    constexpr int iterations = 10'000'000;
    constexpr int n = 10;
    volatile unsigned long long result = 0;

    clock_t start = clock();
    for (int iter = 0; iter < iterations; ++iter) {
        unsigned long long fact = 1;
        for (int i = 2; i <= n; ++i) {
            fact *= i;
        }
        result = fact;
    }
    clock_t end = clock();

    double seconds = (double)(end - start) / CLOCKS_PER_SEC;
    std::cout << "10! = " << result << std::endl;
    std::cout << "Time (clock): " << seconds << " s" << std::endl;
    return 0;
}
