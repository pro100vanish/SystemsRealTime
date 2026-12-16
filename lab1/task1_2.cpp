#include <iostream>
#include <ctime>

unsigned long long Factorial(int n) {
    unsigned long long result = 1;

    for (int i = 2; i <= n; i++) {
        result *= i;
    }

    return result;
}

int main() {
    const int count = 10000000;
    volatile int n = 10;

    unsigned long long sum = 0;

    clock_t start = clock();

    for (int i = 0; i < count; i++) {
        sum += Factorial(n);
    }

    clock_t end = clock();

    double seconds = double(end - start) / CLOCKS_PER_SEC;

    std::cout << "10! = " << Factorial(10) << std::endl;
    std::cout << "Kolichestvo vychisleniy: " << count << std::endl;
    std::cout << "Kontrolnaya summa: " << sum << std::endl;
    std::cout << "Vremya vypolneniya: " << seconds << " sekund" << std::endl;

    return 0;
}