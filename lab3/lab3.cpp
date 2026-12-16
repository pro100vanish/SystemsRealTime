#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#include <functional>

int coins = 0;
int Bob_coins = 0;
int Tom_coins = 0;
int Dead_coins = 0;

std::mutex m;

void coin_sharing(std::string name, int& thief_coins, int& companion_coins) {
    while (true) {
        std::lock_guard<std::mutex> lock(m);

        if (coins == 0) {
            break;
        }

        if (coins == 1 && thief_coins == companion_coins) {
            coins--;
            Dead_coins++;
            std::cout << name << " (pokoyniku): " << thief_coins << " "
                      << companion_coins << " ostalos " << coins << std::endl;
            break;
        }

        if (thief_coins <= companion_coins) {
            coins--;
            thief_coins++;
            std::cout << name << ": " << thief_coins << " "
                      << companion_coins << " ostalos " << coins << std::endl;
        }
    }
}

void Sharing(int n) {
    coins = n;
    Bob_coins = 0;
    Tom_coins = 0;
    Dead_coins = 0;

    std::cout << std::endl;
    std::cout << "Vsego monet: " << n << std::endl;

    std::thread t1(coin_sharing, std::string("Bob"),
                   std::ref(Bob_coins), std::ref(Tom_coins));
    std::thread t2(coin_sharing, std::string("Tom"),
                   std::ref(Tom_coins), std::ref(Bob_coins));

    t1.join();
    t2.join();

    int sum = Bob_coins + Tom_coins + Dead_coins + coins;

    std::cout << "Bob: " << Bob_coins << std::endl;
    std::cout << "Tom: " << Tom_coins << std::endl;
    std::cout << "Pokoynik: " << Dead_coins << std::endl;
    std::cout << "Ostalos: " << coins << std::endl;
    std::cout << "Summa: " << sum << std::endl;
}

int main() {
    int tests[] = {0, 1, 2, 5, 100, 101};

    for (int i = 0; i < 6; i++) {
        Sharing(tests[i]);
    }

    return 0;
}